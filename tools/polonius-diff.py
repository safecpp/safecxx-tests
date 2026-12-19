#!/usr/bin/env python3
"""Cross-check of the Safe C++ borrow checker against Polonius.

Compiles a corpus with the fork, which writes the Polonius input facts of
every function it borrow-checks together with its own verdict
(-fsafecxx-polonius-facts), then runs Polonius on the facts (polonius-check,
in test/tools/polonius-check) and compares the verdicts function by function.

What this checks: given the same MIR, constraints and conflicts, the fork's
liveness, region inference, loan scopes and error detection reach the same
conclusions as Polonius's rules. What it does not check: how the MIR and the
constraints are built from the source, which the facts share with the fork;
the differential test against rustc (borrow-diff.py) covers that from the
other side.

Each function gets one status (see polonius-check): ok, missed (Polonius
finds an error the fork does not: a candidate soundness hole), nll (the fork
finds one only location-insensitive Polonius finds too: expected), extra (the
fork finds one neither Polonius finds: a candidate false positive), or error.

The corpus is any of:
  --suite DIR      every test under DIR that turns the safety feature on and
                   has a RUN line, compiled once per distinct set of -D and
                   -std flags its RUN lines use;
  --generate N     N programs from the differential test's generator
                   (--seed, --size as in borrow-diff.py);
  FILE...          the files given.

Functions whose facts are identical to ones already checked (the same std2
function in many files) are checked once. The facts of functions that are
not ok are kept under OUT/keep with their source; a list of every function
that is not ok is in OUT/report.txt.

The exit status is 1 if anything is missed or fails, 0 otherwise.

Usage:
  polonius-diff.py --clang PATH --checker PATH [--out DIR] [--jobs N]
                   [--suite DIR] [--generate N --seed N --size N] [FILE...]
"""

import argparse
import concurrent.futures
import hashlib
import importlib.util
import os
import random
import re
import shutil
import subprocess
import sys
import threading

RUN_LINE = re.compile(r"^\s*//\s*RUN:.*%safecxx\b(.*)$", re.M)


def flag_sets(path):
    """The flag sets to compile a suite test with, or [] to skip it."""
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()
    if "#feature on safety" not in text:
        return []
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


def generated(args, out):
    """Writes N programs from borrow-diff.py's generator; returns their paths."""
    here = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location(
        "borrow_diff", os.path.join(here, "borrow-diff.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    src = os.path.join(out, "generated")
    os.makedirs(src, exist_ok=True)
    paths = []
    for seed in range(args.seed, args.seed + args.generate):
        size = args.size if args.size else 8 + seed % 23
        _, cxx = mod.Generator(random.Random(seed), size).program()
        path = os.path.join(src, "p%d.cpp" % seed)
        with open(path, "w") as f:
            f.write(cxx)
        paths.append(path)
    return paths


class Run:
    def __init__(self, args):
        self.args = args
        self.lock = threading.Lock()
        self.seen = set()
        self.results = []
        self.duplicates = 0

    def dedupe(self, facts):
        """Removes the function directories under FACTS already checked."""
        for name in sorted(os.listdir(facts)):
            d = os.path.join(facts, name)
            if not os.path.isfile(os.path.join(d, "function.txt")):
                continue
            h = hashlib.sha1()
            for f in sorted(os.listdir(d)):
                with open(os.path.join(d, f), "rb") as fh:
                    h.update(f.encode() + b"\0" + fh.read() + b"\0")
            with self.lock:
                if h.digest() in self.seen:
                    self.duplicates += 1
                    shutil.rmtree(d)
                    continue
                self.seen.add(h.digest())

    def job(self, index, source, flags):
        facts = os.path.join(self.args.out, "facts", str(index))
        shutil.rmtree(facts, ignore_errors=True)
        os.makedirs(facts)
        cmd = [self.args.clang, "-fsyntax-only", "-fno-crash-diagnostics"]
        cmd += flags + ["-Xclang", "-fsafecxx-polonius-facts=" + facts, source]
        try:
            subprocess.run(cmd, stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL, timeout=600)
        except subprocess.TimeoutExpired:
            pass
        self.dedupe(facts)
        p = subprocess.run([self.args.checker, facts], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, text=True, timeout=3600)
        rows = []
        for line in p.stdout.splitlines():
            parts = line.split("\t")
            if len(parts) != 4:
                rows.append(("error", "?", source, line))
                continue
            status, function, d, details = parts
            rows.append((status, function, source, details))
            if status != "ok":
                keep = os.path.join(self.args.out, "keep",
                                    "%d-%s" % (index, os.path.basename(d)))
                shutil.rmtree(keep, ignore_errors=True)
                shutil.copytree(d, keep)
                shutil.copy(source, keep)
                with open(os.path.join(keep, "flags.txt"), "w") as f:
                    f.write(" ".join(flags) + "\n")
        if not self.args.keep_facts:
            shutil.rmtree(facts, ignore_errors=True)
        with self.lock:
            self.results.extend(rows)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--clang", required=True)
    ap.add_argument("--checker", required=True)
    ap.add_argument("--out", default="build/polonius-diff")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--suite")
    ap.add_argument("--generate", type=int, default=0)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--size", type=int, default=14)
    ap.add_argument("--keep-facts", action="store_true")
    ap.add_argument("files", nargs="*")
    args = ap.parse_args()
    args.out = os.path.abspath(args.out)
    for d in ("facts", "keep"):
        shutil.rmtree(os.path.join(args.out, d), ignore_errors=True)
        os.makedirs(os.path.join(args.out, d))

    work = [(f, ["-std=c++20"]) for f in args.files]
    if args.suite:
        for root, _, names in os.walk(args.suite):
            for n in sorted(names):
                if n.endswith((".cpp", ".cxx")):
                    path = os.path.join(root, n)
                    work += [(path, s) for s in flag_sets(path)]
    if args.generate:
        work += [(p, ["-std=c++20"]) for p in generated(args, args.out)]

    run = Run(args)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        list(pool.map(lambda iw: run.job(iw[0], *iw[1]), enumerate(work)))

    counts = {}
    for status, *_ in run.results:
        counts[status] = counts.get(status, 0) + 1
    with open(os.path.join(args.out, "report.txt"), "w") as f:
        for status, function, source, details in sorted(run.results):
            if status != "ok":
                f.write("%s\t%s\t%s\t%s\n" % (status, function, source, details))
    print("compilations: %d" % len(work))
    print("functions checked: %d (and %d duplicates skipped)" %
          (len(run.results), run.duplicates))
    for status in ("ok", "nll", "extra", "missed", "error"):
        print("%s: %d" % (status, counts.get(status, 0)))
    for status in ("missed", "error", "extra"):
        shown = [r for r in run.results if r[0] == status][:20]
        for _, function, source, details in shown:
            print("  %s %s (%s): %s" % (status, function, source, details[:300]))
    return 1 if counts.get("missed") or counts.get("error") else 0


if __name__ == "__main__":
    sys.exit(main())
