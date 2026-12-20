#!/usr/bin/env python3
"""Checks that clang-format keeps the meaning of Safe C++ code.

Every source file under the given directories that turns the safety feature
on is formatted (into OUT, never in place) and checked three ways:

  tokens   the raw token sequence, comments left out, is the same before
           and after; whitespace is all that changed.
  compile  for a test with RUN lines, the original and the formatted copy
           compiled with each RUN line's -std and -D flags give the same
           diagnostics, compared without their locations. This catches a
           parse that depends on whitespace, which the token check cannot.
  stable   formatting the formatted copy again changes nothing.

Usage: format-check.py [--clang C] [--clang-format F] [--style S]
                       [--out DIR] [--jobs N] [--no-compile] PATH...

A PATH is a file or a directory searched for *.cpp and *.h. The report,
one line per failure, is OUT/report.txt; the formatted copies are under
OUT/formatted with the same relative paths. Exits 1 if any check fails.
"""

import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FEATURE = re.compile(r"^\s*#\s*feature\s+on\s+safety\b", re.M)
RUN_LINE = re.compile(r"^\s*//\s*RUN:.*%safecxx\b(.*)$", re.M)
LOCATION = re.compile(r"^[^:\s]+:\d+:\d+: ")
LAMBDA = re.compile(r"\(lambda at [^)]*\)")
WHITESPACE = re.compile(r"\\n|\\t|\\r|\\0?15|\\0?12|\\0?11|\s")


def sources(paths):
    for p in paths:
        if os.path.isfile(p):
            yield p
            continue
        for root, dirs, names in os.walk(p):
            dirs[:] = sorted(d for d in dirs if d != "Output")
            for n in sorted(names):
                if n.endswith((".cpp", ".h")):
                    yield os.path.join(root, n)


def flag_sets(text):
    sets = []
    for m in RUN_LINE.finditer(text):
        args = m.group(1).split()
        flags = [next((a for a in args if a.startswith("-std=")), "-std=c++20")]
        flags += [a for a in args if a.startswith("-D") and len(a) > 2]
        if "-freflection" in args:
            flags += ["-Xclang", "-freflection"]
        if flags not in sets:
            sets.append(flags)
    return sets


class Checker:
    def __init__(self, args):
        self.args = args

    def run(self, cmd, stdin=None):
        return subprocess.run(cmd, input=stdin, capture_output=True,
                              text=True, errors="replace", timeout=600)

    def format(self, text, name):
        # Sorting includes and using-declarations reorders tokens on
        # purpose; both are left out.
        style = self.args.style
        if not style.startswith("{"):
            style = "{BasedOnStyle: %s, SortUsingDeclarations: Never}" % style
        r = self.run([self.args.clang_format, "--style=" + style,
                      "--sort-includes=false", "--assume-filename=" + name],
                     stdin=text)
        if r.returncode != 0:
            raise RuntimeError("clang-format failed: " + r.stderr.strip()[:300])
        return r.stdout

    def tokens(self, path):
        r = self.run([self.args.clang, "-cc1", "-x", "c++", "-dump-raw-tokens",
                      path])
        toks = []
        for line in r.stderr.splitlines():
            m = re.match(r"(\w+)\s+'(.*)'\s+Loc=", line)
            if not m or m.group(1) == "comment":
                continue
            # Whitespace comes as unknown tokens, escaped.
            if m.group(1) == "unknown" and not WHITESPACE.sub("", m.group(2)):
                continue
            # A string literal split in two is the same string.
            if (m.group(1) == "string_literal" and toks and
                    toks[-1][0] == "string_literal"):
                toks[-1] = ("string_literal", toks[-1][1][:-2] + m.group(2)[2:])
                continue
            # `>>` and `> >` close the same two template argument lists.
            if m.group(1) == "greatergreater":
                toks += [("greater", ">")] * 2
                continue
            toks.append((m.group(1), m.group(2)))
        return toks

    def diagnostics(self, path, flags, include_dir):
        r = self.run([self.args.clang, "-fsyntax-only", "-fno-color-diagnostics",
                      "-fno-caret-diagnostics", "-fno-crash-diagnostics",
                      "-iquote", include_dir, "-I", include_dir] + flags +
                     [path])
        lines = []
        for line in r.stderr.splitlines():
            if LOCATION.match(line):
                lines.append(LAMBDA.sub("(lambda)", LOCATION.sub("", line)))
        return r.returncode, sorted(lines)

    def check(self, path):
        with open(path, encoding="utf-8", errors="replace") as f:
            text = f.read()
        if not FEATURE.search(text):
            return None
        rel = os.path.relpath(path, ROOT)
        out = os.path.join(self.args.out, "formatted", rel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        problems = []
        try:
            formatted = self.format(text, path)
        except Exception as e:
            return rel, False, ["error\t" + str(e)]
        with open(out, "w", encoding="utf-8") as f:
            f.write(formatted)
        changed = formatted != text
        if changed:
            a, b = self.tokens(path), self.tokens(out)
            if a != b:
                i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y),
                         min(len(a), len(b)))
                problems.append("tokens\ttoken %d: %s became %s" % (
                    i, a[i] if i < len(a) else "end",
                    b[i] if i < len(b) else "end"))
            if not self.args.no_compile:
                for flags in flag_sets(text):
                    d1 = self.diagnostics(path, flags, os.path.dirname(path))
                    d2 = self.diagnostics(out, flags, os.path.dirname(path))
                    if d1 != d2:
                        only = sorted(set(d2[1]) - set(d1[1]))[:2] or \
                               sorted(set(d1[1]) - set(d2[1]))[:2]
                        problems.append("compile\t%s: exit %d became %d; %s" % (
                            " ".join(flags), d1[0], d2[0], " | ".join(only)))
        try:
            again = self.format(formatted, path)
            if again != formatted:
                problems.append("stable\tformatting again changes it")
        except Exception as e:
            problems.append("error\t" + str(e))
        return rel, changed, problems


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--clang", default=os.path.join(ROOT, "build/llvm-clang/bin/clang"))
    ap.add_argument("--clang-format",
                    default=os.path.join(ROOT, "build/llvm-clang/bin/clang-format"))
    ap.add_argument("--style", default="LLVM")
    ap.add_argument("--out", default=os.path.join(ROOT, "build/format-check"))
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--no-compile", action="store_true")
    ap.add_argument("paths", nargs="+")
    args = ap.parse_args()

    checker = Checker(args)
    files = list(sources(args.paths))
    results = []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as ex:
        for r in ex.map(checker.check, files):
            if r is not None:
                results.append(r)

    counts = {"tokens": 0, "compile": 0, "stable": 0, "error": 0}
    os.makedirs(args.out, exist_ok=True)
    with open(os.path.join(args.out, "report.txt"), "w") as f:
        for rel, _, problems in results:
            for p in problems:
                counts[p.split("\t")[0]] += 1
                f.write(rel + "\t" + p + "\n")
    bad = sum(1 for _, _, p in results if p)
    print("files: %d" % len(results))
    print("changed by formatting: %d" % sum(1 for _, c, _ in results if c))
    for k, v in counts.items():
        print("%s: %d" % (k, v))
    print("files with a problem: %d" % bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
