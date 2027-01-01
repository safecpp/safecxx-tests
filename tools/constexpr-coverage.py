#!/usr/bin/env python3
"""Which constexpr functions of a std2 header the tests evaluate.

Usage: constexpr_coverage.py AST_JSON HEADER TRACE [TRACE ...]
           [--list] [--json FILE] [--fail-under PERCENT]

AST_JSON is 'clang -Xclang -ast-dump=json -Xclang -ast-dump-filter=std2' of a
file that includes the library. HEADER is the header as that dump names it.
Each TRACE is a file written with -Xclang -fsafecxx-constexpr-trace=FILE: the
functions that constant expressions called and that returned. To have the
whole test suite write one: lit --param constexpr_trace=FILE <tests>.

A function counts when a constant expression ran it to its end at least
once. That says it can be evaluated, not that every path of it was.

A function that no constant expression ran is either untested or out of
reach. It is out of reach when it needs an object that a constant expression
can't hold: a class with a destructor of its own that isn't constexpr (a
vector, a string, a box), or a class with a member of such a type. That is so
when the function is a member of such a class, or takes or returns one, or
uses one in its body. The percentages are of the functions within reach.
"""

import argparse
import bisect
import json
import re
import sys

KINDS = {"FunctionDecl", "CXXMethodDecl", "CXXConstructorDecl", "CXXConversionDecl"}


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


RECORDS = {"CXXRecordDecl", "ClassTemplateSpecializationDecl",
           "ClassTemplatePartialSpecializationDecl"}
# The classes as they are written, without the instantiations of templates.
DEFINITIONS = {"CXXRecordDecl", "ClassTemplatePartialSpecializationDecl"}
TEMPLATES = {"ClassTemplateDecl", "TypeAliasTemplateDecl"}


def type_of(node):
    return (node.get("type") or {}).get("qualType", "")


def held_out(docs):
    """{name: why} for the classes, and the aliases of them, whose objects a
    constant expression can't hold. A class template is judged by its
    definition, not by its instantiations: optional<vector<int>> can't be
    held and optional can. An alias counts at namespace scope only, since
    member aliases such as 'iter_type' mean a different type in each class."""
    why = {}
    fields = {}   # class name -> the types of its members
    aliases = {}  # alias name -> the type it names

    def walk(node, parent_kind=None):
        if not isinstance(node, dict):
            return
        kind = node.get("kind")
        name = node.get("name")
        if kind in DEFINITIONS and name and "definitionData" in node:
            dtor = node["definitionData"].get("dtor") or {}
            if dtor.get("nonTrivial") and dtor.get("userDeclared"):
                why.setdefault(name, "has a destructor of its own")
            for child in node.get("inner") or []:
                if isinstance(child, dict) and child.get("kind") == "FieldDecl":
                    fields.setdefault(name, set()).add(type_of(child))
        if (kind in ("TypeAliasDecl", "TypedefDecl") and name
                and parent_kind == "NamespaceDecl"):
            aliases[name] = type_of(node)
        for child in node.get("inner") or []:
            # A template's declaration stands between it and the namespace.
            walk(child, parent_kind if kind in TEMPLATES else kind)

    for doc in docs:
        walk(doc)
    while True:
        pattern = mentions(why)
        more = {}
        for name, types in fields.items():
            if name not in why:
                held = next((m.group(0) for t in sorted(types)
                             if (m := pattern.search(t))), None)
                if held:
                    more[name] = "has a member of type " + held
        for name, target in aliases.items():
            if name not in why and (m := pattern.search(target)):
                more[name] = "is " + m.group(0)
        if not more:
            return why
        why.update(more)


def mentions(names):
    """Matches a type that names one of the classes."""
    if not names:
        return re.compile(r"(?!)")
    return re.compile(r"(?<![\w:])(?:std2::)?(?:%s)(?![\w])"
                      % "|".join(sorted(map(re.escape, names), key=len, reverse=True)))


class Collector:
    def __init__(self, header, names):
        self.header = header
        self.file = None
        self.found = {}   # name offset -> name
        self.reason = {}  # name offset -> why it is out of reach
        self.names = names
        self.pattern = mentions(names)

    def location(self, loc):
        if not isinstance(loc, dict):
            return None
        if "spellingLoc" in loc or "expansionLoc" in loc:
            for part in ("spellingLoc", "expansionLoc"):
                self.location(loc.get(part))
            return None
        if "file" in loc:
            self.file = loc["file"]
        if self.file != self.header or "offset" not in loc:
            return None
        return loc["offset"]

    def uses(self, node):
        """A type in a function's body that names a held-out class."""
        if not isinstance(node, dict):
            return None
        m = self.pattern.search(type_of(node))
        if m:
            return m.group(0)
        for child in node.get("inner") or []:
            found = self.uses(child)
            if found:
                return found
        return None

    def walk(self, node, in_body=False, owner=None):
        if not isinstance(node, dict):
            return
        at = self.location(node.get("loc"))
        rng = node.get("range") or {}
        self.location(rng.get("begin"))
        self.location(rng.get("end"))
        kind = node.get("kind")
        inner = node.get("inner") or []
        if kind in RECORDS and node.get("name"):
            owner = node["name"]
        if (kind in KINDS and at is not None and not in_body
                and node.get("constexpr") and not node.get("isImplicit")
                and any(isinstance(c, dict) and c.get("kind") == "CompoundStmt"
                        for c in inner)):
            self.found.setdefault(at, node.get("name", ""))
            if at not in self.reason:
                signature = self.pattern.search(type_of(node))
                if owner in self.names:
                    self.reason[at] = "a member of " + owner
                elif signature:
                    self.reason[at] = "takes or returns " + signature.group(0)
                else:
                    used = next((u for c in inner
                                 if isinstance(c, dict)
                                 and c.get("kind") == "CompoundStmt"
                                 and (u := self.uses(c))), None)
                    if used:
                        self.reason[at] = "uses " + used
        for child in inner:
            self.walk(child, in_body or kind == "CompoundStmt", owner)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("ast")
    parser.add_argument("header")
    parser.add_argument("traces", nargs="+")
    parser.add_argument("--list", action="store_true",
                        help="list the functions within reach that no "
                             "constant expression ran")
    parser.add_argument("--list-out-of-reach", action="store_true",
                        help="list the functions out of reach, with why")
    parser.add_argument("--json")
    parser.add_argument("--fail-under", type=float)
    args = parser.parse_args()

    with open(args.ast, encoding="utf-8") as f:
        docs = list(documents(f.read()))
    collector = Collector(args.header, held_out(docs))
    for doc in docs:
        collector.walk(doc)
    with open(args.header, "rb") as f:
        data = f.read()
    starts = [0] + [m.end() for m in re.finditer(b"\n", data)]
    text_lines = data.decode("utf-8", "replace").split("\n")

    def place(offset):
        line = bisect.bisect_right(starts, offset)
        return line, offset - starts[line - 1] + 1

    # The parts of the header, from its '// name.h' lines.
    sections = [(i + 1, m.group(1)) for i, row in enumerate(text_lines)
                if (m := re.match(r"// ([a-z_0-9/]+\.h)$", row))]

    def section_of(line):
        name = "(top)"
        for first, title in sections:
            if first > line:
                break
            name = title
        return name

    suffix = "/std2/" + args.header.rsplit("/", 1)[-1]
    ran = set()
    for trace in args.traces:
        with open(trace, encoding="utf-8", errors="replace") as f:
            for row in f:
                where = row.split("\t", 1)[0]
                m = re.match(r"(.*):(\d+):(\d+)$", where)
                if m and m.group(1).endswith(suffix):
                    ran.add((int(m.group(2)), int(m.group(3))))

    functions = sorted((place(at), name, collector.reason.get(at))
                       for at, name in collector.found.items())
    by_section = {}   # part -> [ran, within reach, out of reach]
    missing = []
    out_of_reach = []
    for (line, col), name, reason in functions:
        entry = by_section.setdefault(section_of(line), [0, 0, 0])
        if (line, col) in ran:
            entry[0] += 1
            entry[1] += 1
        elif reason:
            entry[2] += 1
            out_of_reach.append((line, name, reason))
        else:
            entry[1] += 1
            missing.append((line, name))
    done = sum(e[0] for e in by_section.values())
    reach = sum(e[1] for e in by_section.values())
    beyond = sum(e[2] for e in by_section.values())
    percent = 100.0 * done / reach if reach else 100.0

    def share(got, count):
        return "%5.0f%%" % (100.0 * got / count) if count else "     -"

    print("constexpr functions of %s that a constant expression ran"
          % args.header.rsplit("/", 1)[-1])
    print("  %-22s %5s %8s %6s %12s" % ("part", "ran", "in reach", "", "out of reach"))
    for first, title in [(0, "(top)")] + sections:
        if title in by_section:
            got, count, beyond_here = by_section.pop(title)
            print("  %-22s %5d %8d %s %12d"
                  % (title, got, count, share(got, count), beyond_here))
    print("  %-22s %5d %8d %5.1f%% %12d" % ("all", done, reach, percent, beyond))
    if args.list:
        print("\nwithin reach, and not run in any constant expression:")
        for line, name in missing:
            print("  %6d  %s" % (line, name))
    if args.list_out_of_reach:
        print("\nclasses a constant expression can't hold:")
        for name, reason in sorted(collector.names.items()):
            print("  %-26s %s" % (name, reason))
        print("\nout of reach of a constant expression:")
        for line, name, reason in out_of_reach:
            print("  %6d  %-22s %s" % (line, name, reason))
    if args.json:
        with open(args.json, "w") as f:
            json.dump({"ran": done, "in_reach": reach, "out_of_reach": beyond,
                       "total": len(functions),
                       "missing": [{"line": l, "name": n} for l, n in missing],
                       "unreachable": [{"line": l, "name": n, "why": w}
                                       for l, n, w in out_of_reach]},
                      f, indent=1)
    if args.fail_under is not None and percent < args.fail_under:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
