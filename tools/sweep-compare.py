#!/usr/bin/env python3
"""Compare two legacy-sweep output directories.

Usage: sweep-compare.py OLD_DIR NEW_DIR [--show N]

Each directory is the OUTDIR given to legacy-sweep.sh; its src/*.err files
hold the compiler output for each swept test. Paths inside the output are
normalized by removing the sweep directory, and lines are compared as sorted
sets, so diagnostics that only change order don't count.

Prints, for each file whose errors or warnings changed, how many were added
and removed (and up to N of them with --show), then a summary of added and
removed diagnostics grouped by message, with quoted names replaced by 'X'.
Files whose only differences are crash stack traces or assertion line
numbers are listed separately as crash noise.

Read-only: it writes nothing.
"""

import collections
import os
import re
import sys

DIAG = re.compile(r"\b(error|warning):")
CRASH = re.compile(r"^\s*#\d+ 0x|Assertion `|^\s*\d+\.\t|Stack dump|PLEASE submit")
QUOTED = re.compile(r"'[^']*'")


def load(sweep_dir):
    src = os.path.join(sweep_dir, "src")
    prefix = os.path.abspath(sweep_dir)
    out = {}
    for name in os.listdir(src):
        if not name.endswith(".err"):
            continue
        with open(os.path.join(src, name), errors="replace") as f:
            text = f.read().replace(prefix, "")
        out[name] = collections.Counter(text.splitlines())
    return out


def message(line):
    # 'path:line:col: error: text' -> 'error: text' with names elided.
    m = DIAG.search(line)
    return QUOTED.sub("'X'", line[m.start():]) if m else line


def main(argv):
    show = 0
    args = []
    it = iter(argv[1:])
    for a in it:
        if a == "--show":
            show = int(next(it))
        else:
            args.append(a)
    if len(args) != 2:
        print(__doc__.strip().splitlines()[2], file=sys.stderr)
        return 2
    old, new = load(args[0]), load(args[1])

    added_total = collections.Counter()
    removed_total = collections.Counter()
    crash_noise = []
    only_old = sorted(set(old) - set(new))
    only_new = sorted(set(new) - set(old))

    for name in sorted(set(old) & set(new)):
        if old[name] == new[name]:
            continue
        added = new[name] - old[name]
        removed = old[name] - new[name]
        added_d = [l for l in added.elements() if DIAG.search(l)]
        removed_d = [l for l in removed.elements() if DIAG.search(l)]
        if not added_d and not removed_d:
            other = [l for l in (added + removed) if not CRASH.search(l)]
            if all(not l.strip() or "generated." in l for l in other):
                crash_noise.append(name)
                continue
        print(f"{name}: +{len(added_d)} -{len(removed_d)}")
        for l in (["+ " + l for l in added_d] + ["- " + l for l in removed_d])[:show]:
            print("    " + l[:220])
        added_total.update(message(l) for l in added_d)
        removed_total.update(message(l) for l in removed_d)

    print()
    print(f"files: {len(old)} old, {len(new)} new")
    for label, names in (("only in old", only_old), ("only in new", only_new)):
        if names:
            print(f"{label}: {' '.join(names)}")
    if crash_noise:
        print(f"crash noise only: {' '.join(crash_noise)}")
    for label, total in (("added", added_total), ("removed", removed_total)):
        if total:
            print(f"{label} diagnostics:")
            for msg, n in total.most_common():
                print(f"  {n:5d}  {msg[:200]}")
    if not added_total and not removed_total:
        print("no diagnostic changes")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
