#!/usr/bin/env python3
"""Checks that the signatures in spec/std2-guide/*.md show 'constexpr' and
'[[nodiscard]]' where the std2 headers have them, and adds the missing ones.

Usage: std2-guide-signatures.py AST_JSON [--write] [GUIDE_DIR]

AST_JSON is the compiler's account of the library:

  clang++ -std=c++20 -fsyntax-only -Xclang -ast-dump=json \\
      -Xclang -ast-dump-filter=std2 tu.cpp > ast.json

where tu.cpp has '#feature on safety' and includes <std2.h> and
<std2/filesystem.h>.

A signature of the guide is matched to the header's functions of the same
name: those of the class the heading names ('### `stack::size`'), else of
the class the section is about ('## `stack`'), else of a class the page
declares, else the free functions, else all of them. Conversion operators
count as one name. When
these disagree about an attribute, the ones with the signature's number of
parameters decide; when those disagree too, the signature is reported as
ambiguous and left as it is. A signature with no function of its name in the
headers is reported as not found.

Without --write nothing is changed, and the exit status is 1 if a signature
lacks an attribute. With --write the attributes are added: '[[nodiscard]]'
first, 'constexpr' after 'static'. An attribute the guide shows and the
header lacks is reported and never removed.
"""

import json
import pathlib
import re
import sys

FUNCTIONS = {"FunctionDecl", "CXXMethodDecl", "CXXConstructorDecl", "CXXDestructorDecl",
             "CXXConversionDecl"}
CLASSES = {"CXXRecordDecl", "ClassTemplateDecl"}
SPECIALIZATIONS = {"ClassTemplateSpecializationDecl", "ClassTemplatePartialSpecializationDecl"}
NOT_NAMES = {"requires", "noexcept", "safe", "decltype", "sizeof", "alignof", "explicit",
             "static_assert", "if", "while", "for", "return", "unsafe"}
NOT_FUNCTIONS = ("class ", "struct ", "choice ", "interface ", "using ", "namespace ",
                 "enum ", "typedef ", "impl ", "concept ", "#", "friend class ")
SPECIFIERS = ("[[nodiscard]]", "static", "friend", "inline", "virtual", "constexpr", "explicit")


def documents(text):
    decoder = json.JSONDecoder()
    at = 0
    while True:
        while at < len(text) and text[at].isspace():
            at += 1
        if at >= len(text):
            return
        value, at = decoder.raw_decode(text, at)
        yield value


def key(name):
    """A function's name as both sides spell it: without spaces, a
    constructor or destructor without template arguments, and every
    conversion operator as 'operator<conversion>'."""
    if re.match(r"operator\s+\w", name) and not re.match(r"operator\s+(new|delete|rel)\b", name):
        return "operator<conversion>"
    name = re.sub(r"\s+", "", name)
    return name if name.startswith("operator") else name.split("<", 1)[0]


def collect(node, cls, found):
    """The functions under a node, as name -> [(class, parameters, constexpr,
    nodiscard)]. Bodies, implicit functions and the instantiations of a
    template are left out."""
    if not isinstance(node, dict):
        return
    kind = node.get("kind")
    if kind in SPECIALIZATIONS or kind == "CompoundStmt" or node.get("isImplicit"):
        return
    inner = node.get("inner") or []
    if kind in CLASSES and node.get("name"):
        cls = node["name"]
    if kind in FUNCTIONS and node.get("name"):
        kinds = [child.get("kind") for child in inner if isinstance(child, dict)]
        found.setdefault(key(node["name"]), []).append(
            (cls, kinds.count("ParmVarDecl"), bool(node.get("constexpr")),
             "WarnUnusedResultAttr" in kinds))
        return
    seen_function = False
    for child in inner:
        if kind == "FunctionTemplateDecl" and isinstance(child, dict) \
                and child.get("kind") in FUNCTIONS:
            if seen_function:
                continue
            seen_function = True
        collect(child, cls, found)


def after_template_headers(text):
    """The offset of the declaration after its 'template<...>' headers."""
    at = 0
    while True:
        while at < len(text) and text[at].isspace():
            at += 1
        if not text.startswith("template", at):
            return at
        depth, i = 0, text.index("<", at)
        while True:
            depth += {"<": 1, ">": -1}.get(text[i], 0)
            i += 1
            if depth == 0:
                break
        at = i


NAME = re.compile(
    r"(operator\s*(?:\(\s*\)|\[\s*\]|[^\s\w(][^\s(]*|\s[\w:<>^*& ]+?)|~?[A-Za-z_]\w*)"
    r"\s*(?:/\([^)]*\)|/\w+)?\s*\(")


def name_and_parameters(text):
    """The name of the function a declaration declares and how many
    parameters it has, or None if it isn't a function."""
    attributes = re.match(r"(?:\[\[.*?\]\]\s*)*", text).end()
    text = text[attributes:]
    for match in NAME.finditer(text):
        name = key(match[1])
        if name in NOT_NAMES:
            continue
        if "=" in text[: match.start()].replace("operator=", ""):
            return None
        depth, count, empty = 0, 0, True
        for c in text[match.end():]:
            if c in "(<[{":
                depth += 1
            elif c in ")>]}":
                if depth == 0:
                    break
                depth -= 1
            elif c == "," and depth == 0:
                count += 1
            if not c.isspace():
                empty = False
        return name, 0 if empty else count + 1
    return None


def decide(candidates, heading_class, section_class, page_classes, parameters):
    """(constexpr, nodiscard) of the header's functions a signature stands
    for, or None when they disagree."""
    candidates = [c for c in candidates if heading_class and c[0] == heading_class] \
        or [c for c in candidates if section_class and c[0] == section_class] \
        or [c for c in candidates if c[0] in page_classes] \
        or [c for c in candidates if c[0] is None] \
        or candidates
    for group in (candidates, [c for c in candidates if c[1] == parameters]):
        attributes = {c[2:] for c in group}
        if len(attributes) == 1:
            return attributes.pop()
    return None


def with_attributes(statement, at, constexpr, nodiscard):
    """The statement with the attributes added to the declaration at 'at'.
    Lines that continue a parameter list, aligned after its '(', move with it."""
    rest = statement[at:]
    specifiers = []
    while True:
        other = re.match(r"\[\[(?!nodiscard\]\]).*?\]\]", rest)
        if other:
            specifiers.append(other[0])
            rest = rest[other.end():].lstrip(" ")
            continue
        for s in SPECIFIERS:
            if rest.startswith(s) and not rest[len(s): len(s) + 1].isalnum() \
                    and rest[len(s): len(s) + 1] != "_" \
                    and not (s == "explicit" and rest[len(s):].lstrip().startswith("(")):
                specifiers.append(s)
                rest = rest[len(s):].lstrip(" ")
                break
        else:
            break
    before = len(specifiers)
    if constexpr and "constexpr" not in specifiers:
        last = max((i for i, s in enumerate(specifiers)
                    if s in ("[[nodiscard]]", "static", "friend", "inline", "virtual")),
                   default=-1)
        specifiers.insert(last + 1, "constexpr")
    if nodiscard and "[[nodiscard]]" not in specifiers:
        specifiers.insert(0, "[[nodiscard]]")
    if len(specifiers) == before:
        return statement
    old_first = statement[at:].split("\n", 1)[0]
    new = " ".join(specifiers) + " " + rest
    new_first = new.split("\n", 1)[0]
    shift = len(new_first) - len(old_first)
    line_start = statement.rfind("\n", 0, at) + 1
    aligned = at - line_start + old_first.find("(") + 1
    lines = new.split("\n")
    for i in range(1, len(lines)):
        indent = len(lines[i]) - len(lines[i].lstrip(" "))
        if "(" in old_first and indent == aligned:
            lines[i] = " " * shift + lines[i]
    return statement[:at] + "\n".join(lines)


def main():
    args = [a for a in sys.argv[1:] if a != "--write"]
    write = "--write" in sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    root = pathlib.Path(__file__).resolve().parent.parent.parent
    guide = pathlib.Path(args[1]) if len(args) > 1 else root / "spec" / "std2-guide"

    found = {}
    for doc in documents(pathlib.Path(args[0]).read_text(encoding="utf-8")):
        collect(doc, None, found)

    counts = {"right": 0, "lacking": 0}
    not_found, ambiguous, extra = [], [], []
    for path in sorted(guide.glob("*.md")):
        lines = path.read_text(encoding="utf-8").split("\n")
        page_classes = {path.stem}
        for line in lines:
            if m := re.match(r"(?:template<.*>\s*)?(?:class|struct|choice|interface)\s+(\w+)", line):
                page_classes.add(m[1])
            elif m := re.match(r"using\s+(\w+)\s*=", line):
                page_classes.add(m[1])
            elif m := re.match(r"##\s+`(\w+)`", line):
                page_classes.add(m[1])

        heading_class, section_class, in_code, depth, start = None, None, False, 0, None
        out = []
        for line in lines:
            out.append(line)
            if line.startswith("#") and not in_code:
                m = re.match(r"#+\s+`(\w+)::", line)
                heading_class = m[1] if m else None
                if line.startswith("## "):
                    m = re.match(r"##\s+`(\w+)`", line)
                    section_class = m[1] if m else None
            if line.startswith("```"):
                in_code = not in_code and line.startswith("```cpp")
                depth, start = 0, None
                continue
            if not in_code:
                continue
            stripped = line.strip()
            if start is None:
                if not stripped or stripped.startswith("//"):
                    continue
                start = len(out) - 1
            depth += line.count("{") - line.count("}")
            if depth > 0 or not stripped.endswith(";"):
                continue
            statement = "\n".join(out[start:])
            first = start + 1
            at = after_template_headers(statement)
            begin, start, depth = start, None, 0
            if "{" in statement or statement[at:].startswith(NOT_FUNCTIONS):
                continue
            declared = name_and_parameters(statement[at:])
            if not declared:
                continue
            name, parameters = declared
            where = f"{path.name}:{first}: {name}"
            if name not in found:
                not_found.append(where)
                continue
            decided = decide(found[name], heading_class, section_class, page_classes,
                             parameters)
            if decided is None:
                ambiguous.append(where)
                continue
            constexpr, nodiscard = decided
            head = statement[at:]
            has_constexpr = bool(re.match(r"(?:\[\[.*?\]\]\s*)*(?:static\s+|friend\s+)*constexpr\b", head))
            has_nodiscard = bool(re.match(r"(?:\[\[.*?\]\]\s*)*?\[\[nodiscard\]\]", head))
            if (has_constexpr and not constexpr) or (has_nodiscard and not nodiscard):
                extra.append(where)
            changed = with_attributes(statement, at, constexpr, nodiscard)
            if changed == statement:
                counts["right"] += 1
                continue
            counts["lacking"] += 1
            if write:
                out[begin:] = changed.split("\n")
        if write and out != lines:
            path.write_text("\n".join(out), encoding="utf-8")

    for title, items in (("not found in the headers", not_found),
                         ("ambiguous, left as they are", ambiguous),
                         ("attribute in the guide that the header lacks", extra)):
        print(f"{title}: {len(items)}")
        for item in items:
            print(f"  {item}")
    print(f"already right: {counts['right']}")
    print(f"{'changed' if write else 'lacking an attribute'}: {counts['lacking']}")
    sys.exit(0 if write or not counts["lacking"] else 1)


if __name__ == "__main__":
    main()
