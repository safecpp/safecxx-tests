#!/usr/bin/env python3
"""List the public std2 functions that no test calls by name.

A first-pass inventory for planning unit tests. It reads the function names
out of std2.h with regular expressions, then looks for a call of each name
(`.name(`, `->name(`, `::name(` or `name(`) in the test sources. It does not
know types: a name counts as called if any test calls a function of that name
on anything. So every function it lists is certainly untested, and a function
it doesn't list may still be untested for its own type. Coverage measured by
the compiler (llvm-cov) is the accurate figure; this needs no build.

Usage: std2-api-coverage.py [--all]
  --all  also print the functions that are called, with one test that does.
Reads llvm-project/clang/lib/Headers/std2.h and the sources under test/ and
third_party/safe-cpp/libsafecxx/test; writes nothing.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HEADER = os.path.join(ROOT, "llvm-project", "clang", "lib", "Headers", "std2.h")
TEST_DIRS = [
    os.path.join(ROOT, "test"),
    os.path.join(ROOT, "third_party", "safe-cpp", "libsafecxx", "test"),
]

SCOPE = re.compile(
    r"^(\s*)(?:template<.*>\s*)?(class|struct|choice|interface|impl|namespace)\b"
    r"(?:\s*\[\[.*?\]\])*\s*([A-Za-z_][\w:]*)?")
FUNCTION = re.compile(
    r"^(\s*)(?!return\b|if\b|for\b|while\b|else\b|unsafe\b|using\b|static_assert\b"
    r"|requires\b|typedef\b|friend\b|delete\b|new\b|panic\b|drp\b|mut\b|forget\b)"
    r"[\w:<>,^&*\[\]; /()~+.-]*?[\s^&*>]"
    r"(operator\s*(?:\(\)|\[\]|[^\s(]+)|[a-z_][a-z0-9_]*)\s*(?:/\([^)]*\))?\(")
ACCESS = re.compile(r"^\s*(public|private|protected)\s*:")


def functions():
    """Yields (scope, name, line number) for each public function declared in
    std2.h."""
    stack = []  # (indent, kind, name, access)
    seen = set()
    pending_scope = None
    for lineno, raw in enumerate(open(HEADER, encoding="utf-8"), 1):
        line = raw.rstrip("\n")
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        indent = len(line) - len(line.lstrip())
        while stack and indent <= stack[-1][0] and line.strip().startswith("}"):
            stack.pop()
        m = ACCESS.match(line)
        if m and stack:
            stack[-1] = stack[-1][:3] + (m.group(1),)
            continue
        m = SCOPE.match(line)
        if m and not line.rstrip().endswith(";"):
            kind, name = m.group(2), m.group(3) or ""
            access = "private" if kind == "class" else "public"
            stack.append((len(m.group(1)), kind, name, access))
            continue
        m = FUNCTION.match(line)
        if not m:
            continue
        if stack and stack[-1][3] != "public":
            continue
        # Only declarations directly inside a scope, not statements in bodies.
        expected = stack[-1][0] + 2 if stack and stack[-1][1] != "namespace" else (
            stack[-1][0] if stack else 0)
        if stack and stack[-1][1] == "namespace":
            expected = 0
        if len(m.group(1)) != expected:
            continue
        scopes = [s[2] for s in stack if s[1] != "namespace" and s[2]]
        namespaces = [s[2] for s in stack if s[1] == "namespace" and s[2] != "std2"]
        if "detail" in namespaces or any(s[1] == "impl" for s in stack):
            continue
        scope = "::".join(namespaces + scopes) or "(free functions)"
        name = re.sub(r"\s+", "", m.group(2))
        if name in ("safe", "noexcept", "decltype", "sizeof", "static_cast"):
            continue
        if scopes and name == scopes[-1].split("::")[-1]:
            continue  # constructors
        if (scope, name) not in seen:
            seen.add((scope, name))
            yield scope, name, lineno


def test_sources():
    for top in TEST_DIRS:
        for dirpath, dirnames, filenames in os.walk(top):
            dirnames[:] = [d for d in dirnames if d not in ("Output", "single-header")]
            for f in sorted(filenames):
                if f.endswith((".cpp", ".cxx", ".h")):
                    path = os.path.join(dirpath, f)
                    try:
                        yield os.path.relpath(path, ROOT), open(path, encoding="utf-8").read()
                    except (OSError, UnicodeDecodeError):
                        pass


OPERATOR_USES = {
    "operator[]": r"\w\s*\[", "operator==": r"==|!=", "operator<": r"[^<]<[^<=]",
    "operator<=": r"<=", "operator>": r"[^->]>[^>=]", "operator>=": r">=",
    "operator+": r"\w\s*\+\s*\w", "operator-": r"\w\s*-\s*\w", "operator*": r"\*",
    "operator/": r"\w\s*/\s*\w", "operator+=": r"\+=", "operator->": r"->",
    "operator++": r"\+\+", "operator--": r"--", "operator()": r"\)\s*\(",
}


def main():
    show_all = "--all" in sys.argv[1:]
    sources = list(test_sources())
    total = 0
    uncalled = {}
    called = {}
    for scope, name, _ in functions():
        total += 1
        if name.startswith("operator"):
            pattern = OPERATOR_USES.get(name)
            if pattern is None:
                continue  # conversion operators and the like: not searchable by name
            regex = re.compile(pattern)
        else:
            regex = re.compile(r"(?:\.|->|::|\b)" + re.escape(name) + r"\s*\(")
        where = next((path for path, text in sources if regex.search(text)), None)
        (called if where else uncalled).setdefault(scope, []).append((name, where))
    missing = sum(len(v) for v in uncalled.values())
    print("std2 public functions found: %d; never called by name in any test: %d"
          % (total, missing))
    for scope in sorted(uncalled):
        print("  %s: %s" % (scope, ", ".join(n for n, _ in uncalled[scope])))
    if show_all:
        print("called:")
        for scope in sorted(called):
            for name, where in called[scope]:
                print("  %s::%s  (%s)" % (scope, name, where))


if __name__ == "__main__":
    main()
