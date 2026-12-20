#!/usr/bin/env python3
"""Mutation fuzzer for the parser and Sema on Safe C++ input.

Each run takes a file of the suite that turns safety on, makes one to four
token-level mutations, and compiles the result with -fsyntax-only on the
assertions build. A compile that crashes, trips an assertion, reaches
llvm_unreachable or reports an LLVM ERROR is saved; so is one that runs
longer than the timeout. A compile error is the expected outcome and is not
saved.

The dialect overloads '/' (lifetimes) and '^' (borrows), and adds keywords
the grammar accepts only in some places, so the mutations favour the
dialect's own tokens: inserting or replacing with them, deleting, repeating
and swapping tokens, splicing in a line of another file, and cutting the file
short. Preprocessor lines are left alone, so every input still turns safety
on and finds its includes.

The fuzzer is blind: it does not know which mutations reach new code. It
needs no instrumented build, so it runs on build/llvm-clang.

Crashes are grouped by a signature: the failed assertion, the unreachable
message, the LLVM ERROR text, or the first clang:: frame of the stack. Each
group keeps its first three inputs. Every input is reproducible from the
seed and its run number (--replay N --seed S writes run N's input to stdout).

Output (--out): crashes/<signature id>/<run>.cpp with .stderr and .cmd
beside it, timeouts/<run>.cpp, and report.txt. The exit status is 1 when
anything was saved.

Usage:
  parser-fuzz.py --seconds N [--seed S] [--jobs N] [--out DIR]
                 [--clang PATH] [--timeout SECONDS]
  parser-fuzz.py --replay N --seed S
"""

import argparse
import concurrent.futures
import hashlib
import json
import os
import random
import re
import subprocess
import sys
import threading
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TEST = os.path.join(ROOT, "test")
DEFAULT_CLANG = os.path.join(ROOT, "build", "llvm-clang", "bin", "clang++")
SUFFIXES = (".cpp", ".cxx", ".h")
FEATURE = re.compile(r"^\s*#\s*feature\s+on\s+safety", re.M)

# Tokens of the dialect and the punctuation around them.
DICTIONARY = [
    "^", "^const", "^mut", "/a", "/b", "/static", "/(a, b)", "/(a)", "rel",
    "cpy", "drp", "mut", "safe", "unsafe", "match", "=>", "choice",
    "interface", "impl", "self", "self^", "const self^", "[int; 3]",
    "[int; dyn]", "[T; dyn]^", ".none", ".some", "~as_pointer", "~length",
    "~is_send", "__phantom_data", "where", "typename T+", "T~is_send",
    "dyn", "_", "..", "..=", "{", "}", "(", ")", "[", "]", "<", ">", ";",
    ",", "::", "...", "->", "=", "&", "&&", "*", "/", "~", ".", "?", ":",
    "template<typename T>", "auto", "int^", "int^/a", "noexcept",
    "operator rel", "= delete", "= trivial", "= default", "return",
    "break", "continue", "if", "for", "while", "co_await", "co_return",
    "static_assert(true);", "requires", "decltype(", "sizeof(", "0", "1",
    "\"s\"", "'c'", "nullptr", "this", "#", "@", "\\",
]

TOKEN = re.compile(
    r"//[^\n]*|/\*.*?\*/"
    r"|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'"
    r"|[A-Za-z_]\w*|\d[\w.']*"
    r"|::|->|=>|\.\.\.|\.\.=|\.\.|&&|\|\||<<|>>|[<>=!]=|\+\+|--"
    r"|\S",
    re.S)


def collect_corpus():
    files = []
    for dirpath, dirnames, filenames in os.walk(TEST):
        dirnames[:] = [d for d in dirnames if d not in ("Output", ".claude")]
        for name in filenames:
            if not name.endswith(SUFFIXES):
                continue
            path = os.path.join(dirpath, name)
            try:
                text = open(path, errors="replace").read()
            except OSError:
                continue
            if FEATURE.search(text):
                files.append(path)
    return sorted(files)


def tokenize(text):
    """Returns [ws_before, token, mutable] items; joining them gives text."""
    items, pos = [], 0
    directive_lines = set()
    for m in re.finditer(r"^[ \t]*#.*?(?<!\\)$", text, re.M | re.S):
        directive_lines.add((m.start(), m.end()))
    spans = sorted(directive_lines)

    def in_directive(i):
        for s, e in spans:
            if s <= i < e:
                return True
            if s > i:
                break
        return False

    for m in TOKEN.finditer(text):
        tok = m.group(0)
        mutable = not (tok.startswith("//") or tok.startswith("/*")
                       or in_directive(m.start()))
        items.append([text[pos:m.start()], tok, mutable])
        pos = m.end()
    items.append([text[pos:], "", False])
    return items


def mutate(text, other_text, rng):
    items = tokenize(text)
    picks = [i for i, it in enumerate(items) if it[2]]
    if not picks:
        return text, ["no mutable token"]
    log = []
    for _ in range(rng.randint(1, 4)):
        picks = [i for i, it in enumerate(items) if it[2]]
        if not picks:
            break
        i = rng.choice(picks)
        op = rng.choices(
            ["delete", "repeat", "swap", "replace", "insert", "copy",
             "splice", "truncate"],
            weights=[4, 2, 2, 5, 6, 2, 2, 1])[0]
        if op == "delete":
            log.append("delete %r" % items[i][1])
            items[i][1] = ""
        elif op == "repeat":
            log.append("repeat %r" % items[i][1])
            items.insert(i + 1, [" ", items[i][1], True])
        elif op == "swap":
            j = picks[min(picks.index(i) + 1, len(picks) - 1)]
            log.append("swap %r %r" % (items[i][1], items[j][1]))
            items[i][1], items[j][1] = items[j][1], items[i][1]
        elif op == "replace":
            new = rng.choice(DICTIONARY)
            log.append("replace %r with %r" % (items[i][1], new))
            items[i][1] = new
        elif op == "insert":
            new = rng.choice(DICTIONARY)
            log.append("insert %r before %r" % (new, items[i][1]))
            items.insert(i, [" ", new, True])
        elif op == "copy":
            new = items[rng.choice(picks)][1]
            log.append("replace %r with %r" % (items[i][1], new))
            items[i][1] = new
        elif op == "splice":
            lines = [l for l in other_text.splitlines()
                     if l.strip() and not l.lstrip().startswith("#")]
            if lines:
                line = rng.choice(lines)
                log.append("splice %r" % line.strip()[:60])
                items.insert(i, ["\n", line + "\n", False])
        elif op == "truncate":
            log.append("truncate before %r" % items[i][1])
            del items[i:-1]
    return "".join(ws + tok for ws, tok, _ in items), log


def make_input(corpus, seed, run):
    rng = random.Random(seed * 1000003 + run)
    path = rng.choice(corpus)
    other = rng.choice(corpus)
    text = open(path, errors="replace").read()
    other_text = open(other, errors="replace").read()
    mutated, log = mutate(text, other_text, rng)
    return path, mutated, log


CRASH_MARKERS = ("PLEASE submit a bug report", "Stack dump:",
                 "Assertion `", "UNREACHABLE executed", "LLVM ERROR:",
                 "frontend command failed due to signal")


def signature(stderr):
    m = re.search(r"([\w.]+):\d+: [^\n]*Assertion `(.*?)' failed", stderr)
    if m:
        return "assertion %s: %s" % (m.group(1), m.group(2))
    m = re.search(r"UNREACHABLE executed at [^\n]*/([\w.]+):\d+!?", stderr)
    if m:
        before = stderr[:m.start()].rstrip().splitlines()
        return "unreachable %s: %s" % (m.group(1),
                                       before[-1] if before else "")
    m = re.search(r"LLVM ERROR: ([^\n]*)", stderr)
    if m:
        return "llvm error: " + re.sub(r"0x[0-9a-f]+|\d+", "N", m.group(1))
    for line in stderr.splitlines():
        m = re.match(r"\s*#\d+ 0x[0-9a-f]+ .*?(clang::[\w:~<>]+)", line)
        if m:
            return "crash in " + m.group(1)
    m = re.search(r"due to signal (\d+)", stderr)
    return "signal " + (m.group(1) if m else "?")


def compile_one(clang, path, source, work, timeout):
    """Returns (kind, stderr, cmd): kind is ok, crash or timeout."""
    suffix = ".h" if path.endswith(".h") else ".cpp"
    tmp = os.path.join(work, "input-%d%s" % (threading.get_ident(), suffix))
    with open(tmp, "w") as f:
        f.write(source)
    d = os.path.dirname(path)
    cmd = [clang, "-std=c++20", "-fsyntax-only", "-x", "c++",
           "-fno-crash-diagnostics", "-w", "-ferror-limit=20",
           "-I", d, "-I", os.path.join(d, "Inputs"), tmp]
    try:
        p = subprocess.run(cmd, capture_output=True, text=True,
                           errors="replace", timeout=timeout)
    except subprocess.TimeoutExpired:
        return "timeout", "", cmd
    if p.returncode < 0 or p.returncode > 1 or any(
            mk in p.stderr for mk in CRASH_MARKERS):
        return "crash", p.stderr, cmd
    return "ok", "", cmd


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--seconds", type=float, default=60)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--jobs", type=int, default=16)
    ap.add_argument("--out", default=os.path.join(ROOT, "build",
                                                  "parser-fuzz"))
    ap.add_argument("--clang", default=DEFAULT_CLANG)
    ap.add_argument("--timeout", type=float, default=30)
    ap.add_argument("--replay", type=int)
    args = ap.parse_args()

    corpus = collect_corpus()
    if not corpus:
        sys.exit("no file under %s turns safety on" % TEST)
    if args.replay is not None:
        path, source, log = make_input(corpus, args.seed, args.replay)
        sys.stderr.write("from %s: %s\n" % (path, "; ".join(log)))
        sys.stdout.write(source)
        return 0

    work = os.path.join(args.out, "work")
    os.makedirs(work, exist_ok=True)
    groups = {}          # signature -> list of runs
    timeouts = []
    counts = {"ok": 0, "crash": 0, "timeout": 0}
    lock = threading.Lock()
    deadline = time.time() + args.seconds

    def save(run, path, source, log, kind, stderr, cmd):
        with lock:
            counts[kind] += 1
            if kind == "timeout":
                if len(timeouts) >= 5:
                    timeouts.append(run)
                    return
                timeouts.append(run)
                d = os.path.join(args.out, "timeouts")
                sig = None
            else:
                sig = signature(stderr)
                runs = groups.setdefault(sig, [])
                runs.append(run)
                if len(runs) > 3:
                    return
                sid = hashlib.sha1(sig.encode()).hexdigest()[:10]
                d = os.path.join(args.out, "crashes", sid)
            os.makedirs(d, exist_ok=True)
        base = os.path.join(d, str(run))
        with open(base + ".cpp", "w") as f:
            f.write(source)
        with open(base + ".cmd", "w") as f:
            f.write("# run %d, seed %d, from %s\n# %s\n# signature: %s\n%s\n"
                    % (run, args.seed, os.path.relpath(path, ROOT),
                       "; ".join(log), sig, " ".join(cmd)))
        if stderr:
            with open(base + ".stderr", "w") as f:
                f.write(stderr)

    def task(run):
        path, source, log = make_input(corpus, args.seed, run)
        kind, stderr, cmd = compile_one(args.clang, path, source, work,
                                        args.timeout)
        if kind == "ok":
            with lock:
                counts["ok"] += 1
        else:
            save(run, path, source, log, kind, stderr, cmd)

    run = 0
    start = time.time()
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        pending = set()
        while time.time() < deadline:
            while len(pending) < 2 * args.jobs:
                pending.add(pool.submit(task, run))
                run += 1
            done, pending = concurrent.futures.wait(
                pending, timeout=1,
                return_when=concurrent.futures.FIRST_COMPLETED)
            for f in done:
                f.result()
        for f in concurrent.futures.as_completed(pending):
            f.result()
    secs = time.time() - start

    lines = ["corpus: %d files" % len(corpus),
             "runs: %d (seed %d, runs 0-%d) in %ds" % (run, args.seed,
                                                     run - 1, secs),
             "crashes: %d in %d groups" % (counts["crash"], len(groups)),
             "timeouts: %d (over %gs)" % (counts["timeout"], args.timeout)]
    for sig, runs in sorted(groups.items(), key=lambda kv: -len(kv[1])):
        sid = hashlib.sha1(sig.encode()).hexdigest()[:10]
        lines.append("  %s  %4d  %s" % (sid, len(runs), sig[:150]))
    report = "\n".join(lines) + "\n"
    with open(os.path.join(args.out, "report.txt"), "w") as f:
        f.write(report)
    with open(os.path.join(args.out, "groups.json"), "w") as f:
        json.dump({"groups": groups, "timeouts": timeouts}, f, indent=1)
    sys.stdout.write(report)
    return 1 if groups or timeouts else 0


if __name__ == "__main__":
    sys.exit(main())
