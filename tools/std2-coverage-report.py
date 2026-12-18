#!/usr/bin/env python3
"""Summarize which std2 functions the tests executed, from an lcov export.

Usage: std2-coverage-report.py <file.lcov> [--lines]
Written for test/tools/std2-coverage.sh, which produces the export. It reads
the section for std2.h and the header itself, and prints:
  - the public functions that were never instantiated by any test (the
    compiler emitted no code for them, so nothing could call them);
  - the functions that were instantiated but never executed;
  - with --lines, the executable lines that were never reached.
The list of public functions comes from the same regular-expression scan as
std2-api-coverage.py, so it has that script's blind spots: a declaration it
can't parse is missing from the first list.
"""
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location(
    "std2_api", os.path.join(HERE, "std2-api-coverage.py"))
api = importlib.util.module_from_spec(spec)
spec.loader.exec_module(api)


def main():
    path = sys.argv[1]
    show_lines = "--lines" in sys.argv[2:]
    fn_line = {}      # mangled name -> start line
    fn_hits = {}      # mangled name -> count
    line_hits = {}    # line -> max count
    inside = False
    for raw in open(path, encoding="utf-8", errors="replace"):
        raw = raw.rstrip("\n")
        if raw.startswith("SF:"):
            inside = raw.endswith("std2.h")
        elif raw == "end_of_record":
            inside = False
        elif not inside:
            continue
        elif raw.startswith("FN:"):
            line, name = raw[3:].split(",", 1)
            fn_line[name] = int(line)
        elif raw.startswith("FNDA:"):
            count, name = raw[5:].split(",", 1)
            fn_hits[name] = fn_hits.get(name, 0) + int(count)
        elif raw.startswith("DA:"):
            line, count = raw[3:].split(",")[:2]
            line_hits[int(line)] = max(line_hits.get(int(line), 0), int(count))

    started = {}  # start line -> executed by any instantiation
    for name, line in fn_line.items():
        started[line] = started.get(line, False) or fn_hits.get(name, 0) > 0

    source = open(api.HEADER, encoding="utf-8").read().split("\n")
    never_instantiated = []
    never_run = []
    executed = 0
    declared = list(api.functions())
    for scope, name, line in declared:
        # The compiler records a function at the line of its name, which is
        # the declaration line or, for a declaration split over lines, one of
        # the next few.
        lines = [l for l in range(line, line + 4) if l in started]
        if not lines:
            never_instantiated.append((scope, name, line))
        elif not any(started[l] for l in lines):
            never_run.append((scope, name, line))
        else:
            executed += 1

    total_lines = len(line_hits)
    hit_lines = sum(1 for c in line_hits.values() if c > 0)
    print("std2.h: %d public functions found by the scan" % len(declared))
    print("  executed by a test:             %d" % executed)
    print("  instantiated but never run:     %d" % len(never_run))
    print("  never instantiated by any test: %d" % len(never_instantiated))
    print("  lines the compiler emitted code for: %d, reached: %d (%.1f%%)"
          % (total_lines, hit_lines, 100.0 * hit_lines / max(total_lines, 1)))
    for title, items in (("never instantiated", never_instantiated),
                         ("instantiated but never run", never_run)):
        if items:
            print("%s:" % title)
            for scope, name, line in items:
                print("  std2.h:%d  %s::%s" % (line, scope, name))
    if show_lines:
        print("lines never reached:")
        for line in sorted(l for l, c in line_hits.items() if c == 0):
            print("  %5d  %s" % (line, source[line - 1].strip()[:100]))


if __name__ == "__main__":
    main()
