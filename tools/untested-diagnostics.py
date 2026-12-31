#!/usr/bin/env python3
"""Lists the Safe C++ diagnostics that no test seems to produce.

Usage: untested-diagnostics.py [--td FILE ...] [--tests DIR ...] [--variants]

It reads the diagnostic definitions (DiagnosticSafeCxxKinds.td in the fork's
sources by default) and the text of every test, and reports each diagnostic
whose wording appears in no test. Nothing is compiled: the answer comes from
comparing text, so it is a list of places to look, not a proof.

How a diagnostic is matched. Its message is cut into the pieces of literal
text between the placeholders (%0, %select{...}0 and the like). The pieces
that no other diagnostic's message contains are looked for in the tests, and
one of them is enough, since a test may quote only part of a message. For
the same reason the first or the last 30 characters of a long piece count.
A message whose pieces are all shared with other diagnostics can't be told
apart from them and is listed separately. With --variants, the alternatives
of each %select that appear in no test are listed too.

The tests are expected to quote messages as the compiler prints them, in
'expected-error {{...}}' comments or FileCheck lines. A test that checks only
a short part of a message, or matches it with a regular expression, can make
a tested diagnostic look untested.
"""

import argparse
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(os.path.dirname(HERE))
DEFAULT_TD = os.path.join(PROJECT, "llvm-project", "clang", "include", "clang",
                          "Basic", "DiagnosticSafeCxxKinds.td")
DEFAULT_TESTS = [
    os.path.dirname(HERE),
    os.path.join(PROJECT, "llvm-project", "clang", "test", "SafeCxx"),
]
TEST_SUFFIXES = (".cpp", ".cxx", ".c", ".h", ".test", ".py", ".cppm", ".txt")
# Shorter pieces of text are too common to identify a message.
MIN_PIECE = 10
MIN_ALTERNATIVE = 8
# How much of the start or the end of a long piece identifies it.
QUOTED = 30

DEF = re.compile(
    r'def\s+(\w+)\s*:\s*(\w+)\s*<\s*((?:"(?:[^"\\]|\\.)*"\s*)+)', re.S)
STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')


def normalise(text):
    return re.sub(r"\s+", " ", text)


def read_definitions(path):
    """[(name, severity, message)] for the diagnostics of one .td file."""
    with open(path, encoding="utf-8") as f:
        source = re.sub(r"//[^\n]*", "", f.read())
    out = []
    for name, kind, strings in DEF.findall(source):
        if kind == "TextSubstitution":
            continue
        message = "".join(STRING.findall(strings))
        message = message.replace('\\"', '"').replace("\\\\", "\\")
        out.append((name, kind, message))
    return out


def closing_brace(text, start):
    """Index of the '}' that closes the '{' at text[start]."""
    depth = 0
    for i in range(start, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
    return len(text) - 1


def split_alternatives(body):
    """The parts of a %select or %plural body, cut at its own '|'s."""
    parts, depth, current = [], 0, ""
    for ch in body:
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
        if ch == "|" and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += ch
    parts.append(current)
    return parts


def pieces(message, in_choice=False):
    """(fixed, alternatives): the literal text of a message outside any
    %select, and the literal text inside one."""
    fixed, alternatives = [], []
    target = alternatives if in_choice else fixed
    literal = ""
    i = 0
    while i < len(message):
        ch = message[i]
        if ch != "%":
            literal += ch
            i += 1
            continue
        if message.startswith("%%", i):
            literal += "%"
            i += 2
            continue
        target.append(literal)
        literal = ""
        i += 1
        word = re.match(r"[a-z]*", message[i:]).group(0)
        i += len(word)
        if i < len(message) and message[i] == "{":
            end = closing_brace(message, i)
            body = message[i + 1:end]
            i = end + 1
            if word in ("select", "plural", "enum_select"):
                for part in split_alternatives(body):
                    if word == "plural":
                        part = part.split(":", 1)[-1]
                    if word == "enum_select":
                        part = re.sub(r"^%\w+\{", "", part).rstrip("}")
                    sub_fixed, sub_alt = pieces(part, in_choice=True)
                    alternatives.extend(sub_fixed + sub_alt)
        # The argument's number, and a second one for %diff.
        i += len(re.match(r"[0-9]*(?:,[0-9]+)?", message[i:]).group(0))
    target.append(literal)

    def clean(items, shortest):
        seen = []
        for item in items:
            item = normalise(item).strip()
            if len(item) >= shortest and item not in seen:
                seen.append(item)
        return seen

    return clean(fixed, MIN_PIECE), clean(alternatives, MIN_ALTERNATIVE)


def quotable(piece):
    """A piece of a message, and the start and the end of a long one: a test
    often quotes a long message only in part."""
    out = [piece]
    if len(piece) > QUOTED:
        out += [piece[:QUOTED].strip(), piece[-QUOTED:].strip()]
    return out


def read_tests(roots):
    chunks = []
    files = 0
    for root in roots:
        if os.path.isfile(root):
            paths = [root]
        else:
            paths = []
            for directory, subdirs, names in os.walk(root):
                subdirs[:] = [d for d in subdirs if d not in ("Output", "__pycache__", ".git")]
                paths += [os.path.join(directory, n) for n in names
                          if n.endswith(TEST_SUFFIXES)]
        for path in paths:
            if os.path.abspath(path) == os.path.abspath(__file__):
                continue
            try:
                with open(path, encoding="utf-8", errors="replace") as f:
                    text = f.read()
            except OSError:
                continue
            # A message quoted in a comment can run over several lines, each
            # of which starts with the comment marker again.
            text = re.sub(r"\n\s*(//|#)\s?", " ", text)
            chunks.append(normalise(text))
            files += 1
    return "\n".join(chunks), files


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--td", action="append",
                        help="diagnostic definition file (default: the fork's "
                             "DiagnosticSafeCxxKinds.td)")
    parser.add_argument("--tests", action="append",
                        help="directory or file of tests (default: this suite "
                             "and the fork's clang/test/SafeCxx)")
    parser.add_argument("--variants", action="store_true",
                        help="also list the %%select alternatives no test has")
    args = parser.parse_args()

    definitions = []
    for path in args.td or [DEFAULT_TD]:
        if not os.path.isfile(path):
            sys.exit("no such file: %s" % path)
        definitions += read_definitions(path)
    if not definitions:
        sys.exit("no diagnostics found")
    corpus, files = read_tests(args.tests or [d for d in DEFAULT_TESTS if os.path.exists(d)])

    messages = {name: normalise(message) for name, _, message in definitions}
    untested, unclear, variants = [], [], []
    tested = 0
    for name, kind, message in definitions:
        fixed, alternatives = pieces(message)
        others = [text for other, text in messages.items() if other != name]

        def own(piece):
            return not any(piece in text for text in others)

        mine = [p for piece in fixed for p in quotable(piece) if own(p)]
        mine_alt = [p for p in alternatives if own(p)]
        if mine or mine_alt:
            found = any(p in corpus for p in mine + mine_alt)
        else:
            shared = sorted(fixed + alternatives, key=len, reverse=True)
            seen = bool(shared) and shared[0] in corpus
            unclear.append((name, kind, messages[name], seen))
            continue
        if found:
            tested += 1
            for piece in mine_alt:
                if piece not in corpus:
                    variants.append((name, piece))
        else:
            untested.append((name, kind, messages[name]))

    print("%d diagnostics, %d test files read" % (len(definitions), files))
    print("  wording found in a test:      %d" % tested)
    print("  wording found in no test:     %d" % len(untested))
    print("  can't be told from another:   %d" % len(unclear))
    print("  %%select alternatives in no test (of tested diagnostics): %d" % len(variants))

    if untested:
        print("\nIn no test:")
        for kind in sorted({k for _, k, _ in untested}):
            print("\n  %s" % kind)
            for name, k, message in untested:
                if k == kind:
                    print("    %s\n        %s" % (name, message))
    if unclear:
        print("\nCan't be told from another diagnostic (shared wording %s):"
              % "seen / not seen in a test")
        for name, kind, message, seen in unclear:
            print("    %s [%s, %s]\n        %s"
                  % (name, kind, "seen" if seen else "not seen", message))
    if args.variants and variants:
        print("\n%select alternatives in no test:")
        for name, piece in variants:
            print("    %s: %s" % (name, piece))
    return 0


if __name__ == "__main__":
    sys.exit(main())
