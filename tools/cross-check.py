#!/usr/bin/env python3
"""Runs every cross-check of the fork in one go and gives one verdict.

Stages, in order (each can be left out with --skip, or chosen with --only):
  build        test/tools/build-clang.sh (the default targets)
  suite        the Safe C++ lit suite, test/
  clang        Clang's own tests: the 19 directories the fork touches, and
               Format
  tidy         the clang-tidy and clangd tests
  polonius     polonius-diff.py over the suite and over newly generated
               programs: the borrow checker against Polonius
  borrow-diff  borrow-diff.py for a fixed time on new seeds: the borrow
               checker against rustc
  run-diff     run-diff.py for a fixed time on new seeds: generated programs
               that the fork accepts, run under sanitizers and against Rust
  fuzz         fuzz-std2.sh: std2 against std under libFuzzer, ASan and UBSan
  parser-fuzz  parser-fuzz.py: mutated dialect files of the suite compiled
               with -fsyntax-only; any crash, assertion or hang fails the run

The lit stages compare the tests that fail against a baseline, so a test
that failed before (Clang's Driver/env.c) does not fail the run, and a test
that starts failing does. The baseline is build/cross-check/baseline.json;
--update-baseline records the run's failing tests as the new baseline,
which is how the first run is made the reference. The other stages have no
baseline: any disagreement or crash fails the run, because the long runs
before this script was written ended with none (34,500 rustc programs, all
Polonius checks of the suite).

The generated programs of polonius, borrow-diff and run-diff start at the seed after
the last one a run used (kept in build/cross-check/state.json; the first
run starts at 200000, past the seeds the earlier long runs covered), so
each run checks programs no run has checked before. --seed overrides it.

Output: build/cross-check/runs/<date-time>/, with each stage's log and
summary.txt; build/cross-check/latest points to it. The exit status is 0
when every stage that ran passed, 1 otherwise.

Usage:
  cross-check.py [--skip STAGE ...] [--only STAGE ...] [--quick]
                 [--borrow-minutes N] [--run-minutes N]
                 [--polonius-programs N]
                 [--fuzz-seconds N] [--parser-fuzz-seconds N] [--jobs N]
                 [--seed N] [--update-baseline]

--quick is for a check after a change: 2 minutes of borrow-diff,
1 minute of run-diff, 200 Polonius programs, 15 seconds per fuzz driver, 60
seconds of parser-fuzz. The defaults (20 minutes, 10 minutes, 2,000 programs,
120 seconds per driver, 600 seconds of parser-fuzz) are for a nightly run; the
whole run then takes about an hour and a half.
"""

import argparse
import datetime
import json
import os
import re
import shlex
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
BUILD = os.path.join(ROOT, "build", "llvm-clang")
CLANG = os.path.join(BUILD, "bin", "clang")
TOOLS = os.path.join(ROOT, "test", "tools")
STATE_DIR = os.path.join(ROOT, "build", "cross-check")
FIRST_SEED = 200000

STAGES = ["build", "suite", "clang", "tidy", "polonius", "borrow-diff",
          "run-diff", "fuzz", "parser-fuzz"]
LIT_STAGES = ("suite", "clang", "tidy")
CLANG_DIRS = ["Parser", "Preprocessor", "Lexer", "SemaCXX", "AST", "PCH",
              "CodeGenCXX", "SemaTemplate", "Analysis", "APINotes", "Driver",
              "Sema", "Modules", "DebugInfo", "Index", "FixIt", "Misc", "CXX",
              "Frontend", "Format"]


def load_json(path, default):
    try:
        with open(path) as f:
            return json.load(f)
    except (OSError, ValueError):
        return default


def save_json(path, value):
    tmp = path + ".tmp"
    with open(tmp, "w") as f:
        json.dump(value, f, indent=2, sort_keys=True)
        f.write("\n")
    os.replace(tmp, path)


def run_logged(cmd, log, env=None):
    """Runs cmd at the lowest priority, its output to log; the exit status
    and the time it took."""
    start = time.time()
    with open(log, "w") as f:
        f.write("$ %s\n" % " ".join(shlex.quote(c) for c in cmd))
        f.flush()
        status = subprocess.call(["nice", "-n", "19"] + cmd, stdout=f,
                                 stderr=subprocess.STDOUT, cwd=ROOT, env=env)
    return status, time.time() - start


# The sections at the end of lit's output that list tests by outcome.
LIT_BAD_SECTIONS = {
    "Failed Tests": "FAIL",
    "Unexpectedly Passed Tests": "XPASS",
    "Unresolved Tests": "UNRESOLVED",
    "Timed Out Tests": "TIMEOUT",
}


def parse_lit(log):
    """The tests lit lists as failing, unexpectedly passing, unresolved or
    timed out ({name: outcome}), and its totals ({outcome: count})."""
    bad, totals, section = {}, {}, None
    with open(log, errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            m = re.match(r"^(.+?) \(\d+\):$", line)
            if m:
                section = LIT_BAD_SECTIONS.get(m.group(1))
                continue
            if section and line.startswith("  ") and " :: " in line:
                bad[line.strip()] = section
                continue
            section = None
            m = re.match(r"^\s+([A-Za-z ]+?)\s*:\s+(\d+)", line)
            if m:
                totals[m.group(1)] = int(m.group(2))
            m = re.match(r"^Total Discovered Tests: (\d+)", line)
            if m:
                totals["Total"] = int(m.group(1))
    return bad, totals


def lit_stage(name, args, run_dir, baseline):
    log = os.path.join(run_dir, name + ".log")
    if name == "suite":
        cmd = ["lit", "-s", "-j%d" % args.jobs,
               "--param", "safecxx=" + CLANG,
               "--param", "filecheck=" + os.path.join(BUILD, "bin", "FileCheck"),
               os.path.join(ROOT, "test")]
    else:
        tests = os.path.join(BUILD, "tools", "clang", "test")
        if name == "clang":
            paths = [os.path.join(tests, d) for d in CLANG_DIRS]
        else:
            extra = os.path.join(BUILD, "tools", "clang", "tools", "extra")
            paths = [os.path.join(extra, "test", "clang-tidy"),
                     os.path.join(extra, "clangd", "test")]
        cmd = [os.path.join(BUILD, "bin", "llvm-lit"), "-s",
               "-j%d" % args.jobs] + paths
    status, secs = run_logged(cmd, log)
    bad, totals = parse_lit(log)
    old = baseline.get(name, {})
    fixed = sorted(t for t in old if t not in bad)
    # With --update-baseline this run's failures become the baseline, so
    # none of them is new.
    known = dict(bad) if args.update_baseline else old
    new = sorted(t for t in bad if t not in known)
    # lit exits non-zero whenever a test fails, known or not; with no test
    # listed, lit itself failed.
    ok = not new and (status == 0 or bool(bad))
    if not bad and status != 0:
        new = ["lit exited with status %d and listed no test; see %s"
               % (status, log)]
    counts = ", ".join("%s %d" % (k.lower(), v) for k, v in totals.items()
                       if k != "Total")
    lines = ["%d tests: %s" % (totals.get("Total", 0), counts)]
    for t in new:
        lines.append("NEW %s: %s" % (bad.get(t, "FAIL"), t))
    for t in sorted(t for t in bad if t in known):
        tag = "known" if t in old else "baselined"
        lines.append("%s %s: %s" % (tag, bad[t], t))
    for t in fixed:
        lines.append("no longer failing: %s" % t)
    return ok, secs, lines, {"bad": bad}


def polonius_stage(args, run_dir, seed):
    checker = os.path.join(ROOT, "build", "polonius-check", "release",
                           "polonius-check")
    if not os.access(checker, os.X_OK):
        return None, 0, ["skipped: %s is not built (CARGO_TARGET_DIR="
                         "build/polonius-check cargo build --release in "
                         "test/tools/polonius-check)" % checker], {}
    out = os.path.join(run_dir, "polonius")
    log = os.path.join(run_dir, "polonius.log")
    cmd = [sys.executable, os.path.join(TOOLS, "polonius-diff.py"),
           "--clang", CLANG, "--checker", checker, "--out", out,
           "--jobs", str(args.jobs), "--suite", os.path.join(ROOT, "test"),
           "--generate", str(args.polonius_programs), "--seed", str(seed),
           "--size", "0"]
    status, secs = run_logged(cmd, log)
    counts = {}
    with open(log, errors="replace") as f:
        for line in f:
            m = re.match(r"^(ok|nll|extra|missed|error|compilations|"
                         r"functions checked): (\d+)", line)
            if m:
                counts[m.group(1)] = int(m.group(2))
    ok = (status == 0 and "ok" in counts and not counts.get("extra")
          and not counts.get("missed") and not counts.get("error"))
    lines = ["seeds %d-%d, %d functions: ok %d, nll %d, extra %d, missed %d, "
             "error %d" % (seed, seed + args.polonius_programs - 1,
                           counts.get("functions checked", 0),
                           counts.get("ok", 0), counts.get("nll", 0),
                           counts.get("extra", 0), counts.get("missed", 0),
                           counts.get("error", 0))]
    if not ok:
        lines.append("see %s and %s" % (log, os.path.join(out, "report.txt")))
    return ok, secs, lines, {"next_seed": seed + args.polonius_programs}


def borrow_diff_stage(args, run_dir, seed):
    out = os.path.join(run_dir, "borrow-diff")
    log = os.path.join(run_dir, "borrow-diff.log")
    cmd = [sys.executable, os.path.join(TOOLS, "borrow-diff.py"),
           "--clang", CLANG, "--out", out, "--seed", str(seed),
           "--count", "500", "--size", "0", "--jobs", str(args.jobs),
           "--minutes", str(args.borrow_minutes)]
    status, secs = run_logged(cmd, log)
    text = open(log, errors="replace").read()
    programs = re.search(r"^programs: (\d+)", text, re.M)
    programs = int(programs.group(1)) if programs else 0
    saved = {}
    for kind in ("unsound", "strict", "other", "kind"):
        d = os.path.join(out, kind)
        saved[kind] = (len([n for n in os.listdir(d) if n.endswith(".cpp")])
                       if os.path.isdir(d) else 0)
    ok = status == 0 and programs > 0
    lines = ["seeds %d-%d, %d programs: candidate holes %d, false positives "
             "%d, other %d, different kinds %d"
             % (seed, seed + programs - 1, programs, saved["unsound"],
                saved["strict"], saved["other"], saved["kind"])]
    if not ok:
        lines.append("see %s and the programs under %s" % (log, out))
    return ok, secs, lines, {"next_seed": seed + max(programs, 1)}


def run_diff_stage(args, run_dir, seed):
    out = os.path.join(run_dir, "run-diff")
    log = os.path.join(run_dir, "run-diff.log")
    status, secs = run_logged(
        [sys.executable, os.path.join(TOOLS, "run-diff.py"),
         "--clang", CLANG + "++", "--out", out, "--seed", str(seed),
         "--jobs", str(max(1, args.jobs // 4)),
         "--minutes", str(args.run_minutes)], log)
    text = open(log, errors="replace").read()
    totals = re.findall(r"^\.\.\. (.*), next seed (\d+)", text, re.M)
    ok = status == 0 and bool(totals)
    lines = ["from seed %d: %s" % (seed, totals[-1][0] if totals else "no result")]
    if not ok:
        lines.append("see %s and the programs under %s" % (log, out))
    return ok, secs, lines, {
        "next_seed": int(totals[-1][1]) if totals else seed + 1}


def fuzz_stage(args, run_dir):
    log = os.path.join(run_dir, "fuzz.log")
    status, secs = run_logged(
        ["bash", os.path.join(TOOLS, "fuzz-std2.sh"), str(args.fuzz_seconds)],
        log)
    lines = [l.rstrip() for l in open(log, errors="replace")
             if not l.startswith("$ ")]
    return status == 0, secs, lines, {}


def parser_fuzz_stage(args, run_dir, seed):
    out = os.path.join(run_dir, "parser-fuzz")
    log = os.path.join(run_dir, "parser-fuzz.log")
    status, secs = run_logged(
        [sys.executable, os.path.join(TOOLS, "parser-fuzz.py"),
         "--seconds", str(args.parser_fuzz_seconds), "--seed", str(seed),
         "--jobs", str(args.jobs), "--out", out,
         "--clang", os.path.join(BUILD, "bin", "clang++")], log)
    lines = [l.rstrip() for l in open(log, errors="replace")
             if not l.startswith("$ ")]
    if status != 0:
        lines.append("see %s" % os.path.join(out, "report.txt"))
    return status == 0, secs, lines, {"next_seed": seed + 1}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--skip", nargs="*", default=[], choices=STAGES)
    ap.add_argument("--only", nargs="*", default=[], choices=STAGES)
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--borrow-minutes", type=float)
    ap.add_argument("--run-minutes", type=float)
    ap.add_argument("--polonius-programs", type=int)
    ap.add_argument("--fuzz-seconds", type=int)
    ap.add_argument("--parser-fuzz-seconds", type=int)
    ap.add_argument("--jobs", type=int, default=16)
    ap.add_argument("--seed", type=int)
    ap.add_argument("--update-baseline", action="store_true")
    args = ap.parse_args()
    for name, quick, full in (("borrow_minutes", 2, 20),
                              ("run_minutes", 1, 10),
                              ("polonius_programs", 200, 2000),
                              ("fuzz_seconds", 15, 120),
                              ("parser_fuzz_seconds", 60, 600)):
        if getattr(args, name) is None:
            setattr(args, name, quick if args.quick else full)

    stages = [s for s in STAGES
              if (not args.only or s in args.only) and s not in args.skip]
    os.makedirs(os.path.join(STATE_DIR, "runs"), exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    run_dir = os.path.join(STATE_DIR, "runs", stamp)
    os.makedirs(run_dir)
    latest = os.path.join(STATE_DIR, "latest")
    if os.path.islink(latest):
        os.remove(latest)
    if not os.path.exists(latest):
        os.symlink(os.path.join("runs", stamp), latest)

    state_path = os.path.join(STATE_DIR, "state.json")
    state = load_json(state_path, {})
    baseline_path = os.path.join(STATE_DIR, "baseline.json")
    baseline = load_json(baseline_path, {})
    seed = args.seed if args.seed is not None else state.get(
        "next_seed", FIRST_SEED)

    git = subprocess.run(["git", "-C", os.path.join(ROOT, "llvm-project"),
                          "rev-parse", "--short", "HEAD"],
                         capture_output=True, text=True).stdout.strip()
    summary = ["cross-check %s, fork %s, stages: %s"
               % (stamp, git or "?", " ".join(stages)), ""]
    results, new_baseline = {}, dict(baseline)

    def report(name, ok, secs, lines):
        verdict = {True: "PASS", False: "FAIL", None: "SKIP"}[ok]
        head = "%-12s %s  (%dm%02ds)" % (name, verdict, secs // 60, secs % 60)
        print(head, flush=True)
        summary.append(head)
        for l in lines:
            print("  " + l, flush=True)
            summary.append("  " + l)
        results[name] = ok

    next_seed = seed
    for name in stages:
        if name == "build":
            status, secs = run_logged(
                ["bash", os.path.join(TOOLS, "build-clang.sh")],
                os.path.join(run_dir, "build.log"))
            report(name, status == 0, secs,
                   [] if status == 0 else ["see " + os.path.join(run_dir, "build.log")])
            if status != 0:
                break
        elif name in LIT_STAGES:
            ok, secs, lines, extra = lit_stage(name, args, run_dir, baseline)
            report(name, ok, secs, lines)
            new_baseline[name] = extra["bad"]
        elif name == "polonius":
            ok, secs, lines, extra = polonius_stage(args, run_dir, seed)
            report(name, ok, secs, lines)
            next_seed = max(next_seed, extra.get("next_seed", seed))
        elif name == "borrow-diff":
            ok, secs, lines, extra = borrow_diff_stage(args, run_dir, seed)
            report(name, ok, secs, lines)
            next_seed = max(next_seed, extra.get("next_seed", seed))
        elif name == "run-diff":
            ok, secs, lines, extra = run_diff_stage(args, run_dir, seed)
            report(name, ok, secs, lines)
            next_seed = max(next_seed, extra["next_seed"])
        elif name == "fuzz":
            ok, secs, lines, extra = fuzz_stage(args, run_dir)
            report(name, ok, secs, lines)
        elif name == "parser-fuzz":
            ok, secs, lines, extra = parser_fuzz_stage(args, run_dir, seed)
            report(name, ok, secs, lines)
            next_seed = max(next_seed, extra["next_seed"])

    if args.seed is None and next_seed > seed:
        state["next_seed"] = next_seed
        save_json(state_path, state)
    if args.update_baseline:
        save_json(baseline_path, new_baseline)
        summary.append("")
        summary.append("baseline updated: %s" % baseline_path)

    failed = [n for n, ok in results.items() if ok is False]
    verdict = "FAIL (%s)" % ", ".join(failed) if failed else "PASS"
    summary += ["", "verdict: " + verdict]
    print("verdict: " + verdict)
    with open(os.path.join(run_dir, "summary.txt"), "w") as f:
        f.write("\n".join(summary) + "\n")
    print("summary: " + os.path.join(run_dir, "summary.txt"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
