#!/usr/bin/env python3
"""Runs generated Safe C++ programs, to test what the compiler accepts.

Takes the random programs of borrow-diff.py, keeps those that the Safe C++
compiler accepts, and runs them:

  - without optimization and with -O2, and compares what they print with the
    same program in Rust, built by rustc;
  - with AddressSanitizer and UndefinedBehaviorSanitizer;
  - with ThreadSanitizer, for programs that start threads.

A program without `unsafe` that a sanitizer stops is a bug in the compiler or
in std2. Different output is one in either, or in this script. A panic is an
outcome like any other: both programs have to panic at the same place.

The programs differ from borrow-diff.py's in what they do when they run, not in
which rules they try: the conditions change from call to call and run out, so
that loops end; vectors and maps start with elements; and every program prints
its sum and, from the destructors of D, what they read, which shows when
objects are destroyed. The order of threads isn't fixed, so programs with
threads are not compared, and a program where a thread waits forever is stopped
and counted.

Programs are compiled many to a file, one function each. Each batch stays under
OUT/work while it runs. What fails is saved under OUT/<kind>/<seed>.txt, with
both programs and what they printed:
  unsound    rustc refuses it for a borrow error; it isn't run
  sanitizer  a sanitizer stopped it
  crash      it ended by a signal other than a panic's
  output     it printed something else than Rust's
  compile    a batch that the checks accept doesn't compile

--self-test runs programs with known faults instead, and fails unless each is
found.

The exit status is 1 if anything was saved, 0 otherwise.

Usage:
  run-diff.py --clang PATH [--rustc PATH] [--out DIR] [--seed N] [--minutes N]
              [--count PROGRAMS_PER_BATCH] [--jobs N] [--self-test]
"""

import argparse
import concurrent.futures
import importlib.util
import os
import random
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("borrow_diff", os.path.join(HERE, "borrow-diff.py"))
borrow_diff = importlib.util.module_from_spec(spec)
spec.loader.exec_module(borrow_diff)

# cond() follows a fixed sequence that the program's number starts, and is
# false after 60 calls. note() prints at once, so that a panic loses nothing.
RUST_RUNTIME = """\
use std::sync::atomic::{AtomicU32, Ordering};
static STATE: AtomicU32 = AtomicU32::new(0);
static LEFT: AtomicU32 = AtomicU32::new(60);
fn cond() -> bool {
    let left = LEFT.load(Ordering::Relaxed);
    if left == 0 { return false; }
    LEFT.store(left - 1, Ordering::Relaxed);
    let x = STATE.load(Ordering::Relaxed).wrapping_mul(1103515245).wrapping_add(12345);
    STATE.store(x, Ordering::Relaxed);
    (x >> 16) % 8 < 5
}
fn note(x: i32) { println!("{}", x); }
"""
RUST_MAIN = """\
fn main() {
    let n: u32 = std::env::args().nth(1).unwrap().parse().unwrap();
    STATE.store(n, Ordering::Relaxed);
    let r = match n {
%s        _ => std::process::exit(3),
    };
    note(r);
    println!("end");
}
"""

CXX_RUNTIME = """\
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <chrono>
static unsigned state, left = 60;
bool cond() safe {
  unsafe {
    if (left == 0) return false;
    --left;
    state = state * 1103515245u + 12345u;
    return (state >> 16) % 8 < 5;
  }
}
void note(int x) safe { unsafe { std::printf("%d\\n", x); std::fflush(stdout); } }
"""
CXX_MAIN = """\
int main(int argc, char** argv) {
  state = std::atoi(argv[1]);
  int r = 0;
  switch (state) {
%s  default: return 3;
  }
  note(r);
  // Threads that were not joined get to finish.
  if (argc > 2) std::this_thread::sleep_for(std::chrono::milliseconds(20));
  std::puts("end");
}
"""


def replace(text, old, new):
    assert text.count(old) == 1, old
    return text.replace(old, new)


def preludes():
    rust = borrow_diff.RUST_PRELUDE.split("pub fn test()")[0]
    rust = replace(rust, "fn cond() -> bool { true }\n", "")
    rust = replace(rust, "impl<'a> Drop for D<'a> { fn drop(&mut self) {} }",
                   "impl<'a> Drop for D<'a> { fn drop(&mut self) { note(*self.p); } }")
    rust = rust.replace("use std::rc::Rc;\n", "use std::rc::Rc;\n" + RUST_RUNTIME, 1)
    cxx = borrow_diff.CXX_PRELUDE.split("int test() safe")[0]
    cxx = replace(cxx, "bool cond() safe { return true; }\n", "")
    cxx = replace(cxx, "~D() safe {}", "~D() safe { note(*p); }")
    cxx = cxx.replace("#include <std2/sync.h>\n", "#include <std2/sync.h>\n" + CXX_RUNTIME, 1)
    return rust, cxx


class Generator(borrow_diff.Generator):
    """The generator of borrow-diff.py, with values that programs can use."""

    def decl_int(self):
        name = self.fresh("x")
        # Different values, so that reading the wrong object shows.
        val = 100 * self.counter + self.rng.randrange(10)
        self.emit("let mut %s = %d;" % (name, val), "int %s = %d;" % (name, val))
        self.declare(name, 'int')

    def decl_vector(self):
        name = self.fresh("v")
        items = ", ".join(str(self.rng.randrange(1000)) for _ in range(self.rng.randrange(1, 5)))
        self.emit("let mut %s: Vec<i32> = vec![%s];" % (name, items),
                  "std2::vector<int> %s{%s};" % (name, items))
        self.declare(name, 'vec')

    def clear_vector(self):
        v = self.one('vec')
        if not v:
            return False
        super().clear_vector()
        if self.rng.random() < 0.8:
            val = self.rng.randrange(1000)
            self.emit("%s.push(%d);" % (v.name, val), "mut %s.push_back(%d);" % (v.name, val))

    def read_borrow_vector(self):
        v = self.one('vref')
        if not v:
            return False
        self.emit("if %s.len() > 0 { sink += *%s[%s.len() - 1]; }" % (v.name, v.name, v.name),
                  "if (%s.size() > 0) { sink += *%s[%s.size() - 1]; }" % (v.name, v.name, v.name))

    def insert_map(self):
        v, key = self.one('map'), self.place()
        if not v or not key:
            return False
        val = self.rng.randrange(1000)
        self.emit("%s.insert(%s, %d);" % (v.name, key[0], val),
                  "mut %s.insert(%s, %d);" % (v.name, key[1], val))

    def get_map(self):
        v, key = self.one('map'), self.place()
        if not v or not key:
            return False
        if self.rng.random() < 0.8:
            self.emit("%s.insert(%s, 7);" % (v.name, key[0]),
                      "mut %s.insert(%s, 7);" % (v.name, key[1]))
        name = self.fresh("r")
        self.emit("let mut %s = %s.get(&%s).unwrap();" % (name, v.name, key[0]),
                  "const int^ %s = %s.get(^const %s).or_panic();" % (name, v.name, key[1]))
        self.declare(name, 'shr')

    # A guard of a mutex that is locked already makes Rust wait forever, so
    # most locks are left in a scope of their own.
    def lock_mutex(self):
        if self.rng.random() < 0.2 or self.depth >= 3:
            return super().lock_mutex()
        if not self.visible('mtx') and not self.visible('arcm'):
            return False
        self.open("{", "{")
        super().lock_mutex()
        self.body(self.rng.randrange(0, 2))
        self.close()

    def function(self, number):
        # Threads are rare otherwise.
        if number % 4 == 0:
            self.decl_int()
            while not self.visible('arcm'):
                self.decl_mutex()
            self.spawn()
        # Statements that were tried and gave nothing leave no text.
        self.body(self.size)
        rust = "fn test%d() -> i32 {\n    let mut sink = 0i32;\n%s\n    sink\n}\n" % (
            number, "\n".join(self.rust))
        cxx = "int test%d() safe {\n  int sink = 0;\n%s\n  return sink;\n}\n" % (
            number, "\n".join(self.cxx))
        return rust, cxx


class Program:
    def __init__(self, seed, number, rust, cxx):
        self.seed, self.number, self.rust, self.cxx = seed, number, rust, cxx
        self.threads = "std2::thread" in cxx


def run(cmd, timeout, env=None):
    """(exit status or None after the timeout, standard output, standard error)"""
    try:
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                           errors="replace", timeout=timeout, env=env)
        return p.returncode, p.stdout, p.stderr
    except subprocess.TimeoutExpired as e:
        text = [t.decode(errors="replace") if t else "" for t in (e.stdout, e.stderr)]
        return None, text[0], text[1]


def write(path, prelude, functions, main):
    """Writes the file; returns the first line of each function."""
    lines, starts = prelude.count("\n") + 1, []
    for text in functions:
        starts.append(lines)
        lines += text.count("\n")
    with open(path, "w") as f:
        f.write(prelude + "".join(functions) + main)
    return starts


def refused(output, path, starts):
    """{index of a function: the errors in it} from a compiler's messages, and
    the errors elsewhere."""
    found, elsewhere = {}, []
    pattern = re.compile(r"^(?:error.*\n +--> )?%s:(\d+):\d+(?:: (?:fatal )?error: .*)?$"
                         % re.escape(path), re.M)
    for m in pattern.finditer(output):
        if "error" not in m.group(0):
            continue
        line = int(m.group(1))
        index = sum(start <= line for start in starts) - 1
        if index >= 0:
            found.setdefault(index, []).append(m.group(0))
        else:
            elsewhere.append(m.group(0))
    return found, elsewhere


# The sanitizers first, because they say what is wrong.
MODES = {
    "asan": ["-O1", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined"],
    "tsan": ["-O1", "-g", "-fsanitize=thread"],
    "O0": ["-O0"],
    "O2": ["-O2"],
}
SANITIZER = re.compile(r"(?:ERROR|WARNING): \w+Sanitizer|runtime error:")
ENV = dict(os.environ, ASAN_OPTIONS="detect_leaks=1:detect_stack_use_after_return=1",
           TSAN_OPTIONS="halt_on_error=1")


class Batch:
    def __init__(self, args, first):
        self.args, self.first = args, first
        self.stem = os.path.join(args.out, "work", "b%d" % first)
        self.counts = dict.fromkeys(
            ("generated", "accepted", "compared", "panicked", "threads", "waited"), 0)
        self.saved = []

    def save(self, kind, program, text):
        self.saved.append((kind, program.seed))
        directory = os.path.join(self.args.out, kind)
        os.makedirs(directory, exist_ok=True)
        with open(os.path.join(directory, "%d.txt" % program.seed), "w") as f:
            f.write("%s\n\n== Safe C++\n%s\n== Rust\n%s" % (text, program.cxx, program.rust))

    def generate(self):
        programs = []
        for number in range(self.args.count):
            seed = self.first + number
            size = 8 + seed % 23
            rust, cxx = Generator(random.Random(seed), size).function(number)
            programs.append(Program(seed, number, rust, cxx))
        return programs

    def accepted(self, programs, prelude):
        path = self.stem + ".check.cpp"
        starts = write(path, prelude, [p.cxx for p in programs], "")
        _, _, err = run([self.args.clang, "-std=c++20", "-fsyntax-only", "-ferror-limit=0",
                         path], 600)
        bad, elsewhere = refused(err, path, starts)
        if elsewhere or not (bad or "error:" not in err):
            sys.exit("the prelude doesn't compile:\n" + err[:3000])
        return [p for i, p in enumerate(programs) if i not in bad]

    def build_rust(self, programs, prelude):
        """Builds the programs, without those that rustc refuses."""
        path = self.stem + ".rs"
        while programs:
            main = RUST_MAIN % "".join("        %d => test%d(),\n" % (p.number, p.number)
                                       for p in programs)
            starts = write(path, prelude, [p.rust for p in programs], main)
            code, _, err = run([self.args.rustc, "--edition", "2021", "-O", "-Cpanic=abort",
                                path, "-o", self.stem + ".rust"], 600)
            if code == 0:
                return programs
            bad, _ = refused(err, path, starts)
            if not bad:
                sys.exit("rustc: " + err[:3000])
            for i, errors in bad.items():
                self.save("unsound", programs[i], "\n".join(errors))
            programs = [p for i, p in enumerate(programs) if i not in bad]
        return programs

    def build(self, programs, prelude):
        path = self.stem + ".cpp"
        main = CXX_MAIN % "".join("  case %d: r = test%d(); break;\n" % (p.number, p.number)
                                  for p in programs)
        write(path, prelude, [p.cxx for p in programs], main)
        modes = [m for m in MODES if m != "tsan" or any(p.threads for p in programs)]
        compiled = [subprocess.Popen([self.args.clang, "-std=c++20", *MODES[m], path, "-lstdc++",
                                      "-pthread", "-o", "%s.%s" % (self.stem, m)],
                                     stderr=subprocess.PIPE, text=True, errors="replace")
                    for m in modes]
        errors = [p.communicate()[1] for p in compiled]
        good = [m for m, p in zip(modes, compiled) if p.returncode == 0]
        for m, p, err in zip(modes, compiled, errors):
            if p.returncode:
                self.save("compile", programs[0], "%s, the batch from %d:\n%s" %
                          (m, self.first, err[:20000]))
        return good

    def check(self, program, modes):
        number = str(program.number)
        if program.threads:
            self.counts["threads"] += 1
        else:
            rust = run([self.stem + ".rust", number], 10)
            if rust[0] is None:
                self.counts["waited"] += 1
            elif rust[0] != 0:
                self.counts["panicked"] += 1
        for mode in modes:
            if (mode == "tsan") > program.threads:
                continue
            extra = ["threads"] if program.threads else []
            code, out, err = run(["%s.%s" % (self.stem, mode), number, *extra], 10, ENV)
            report = "%s: exit %s\n%s%s" % (mode, code, out[-2000:], err[:8000])
            if SANITIZER.search(err):
                return self.save("sanitizer", program, report)
            if code is None:
                if program.threads:
                    self.counts["waited"] += 1
                    return None
                if rust[0] is None:
                    continue
                return self.save("output", program, report + "\nRust: " + repr(rust))
            if code not in (0, -6) or (code == -6 and not re.search(r"^\S+:\d+:\d+$", err, re.M)):
                return self.save("crash", program, report)
            if program.threads:
                continue
            # Where Rust waits for a mutex that it has locked itself, std2 may
            # panic.
            same = out == rust[1] and (rust[0] is None or (code == 0) == (rust[0] == 0))
            if not same:
                return self.save("output", program, "%s\n== Rust's output: exit %s\n%s%s" %
                                 (report, rust[0], rust[1][-2000:], rust[2][:2000]))
        if not program.threads:
            self.counts["compared"] += 1
        return None

    def go(self):
        rust, cxx = preludes()
        programs = self.generate()
        self.counts["generated"] = len(programs)
        programs = self.build_rust(self.accepted(programs, cxx), rust)
        self.counts["accepted"] = len(programs)
        if programs:
            modes = self.build(programs, cxx)
            for p in programs:
                self.check(p, modes)
        work = os.path.dirname(self.stem)
        for name in os.listdir(work):
            if name.startswith(os.path.basename(self.stem) + "."):
                os.remove(os.path.join(work, name))
        return self


# Programs with a fault, and the kind that each has to be saved as.
FAULTS = [
    ("sanitizer", "  int* p = nullptr;\n  unsafe { int* q = new int(1); delete q; p = q; sink = *p; }"),
    ("sanitizer", "  unsafe { int x = 2147483647; asm(\"\" : \"+r\"(x)); [int; 2]* a = nullptr; sink = (*a)[1]; }"),
    ("sanitizer", "  { std2::string s(\"a\"); unsafe { std2::string* p = &s; "
                  "p->~basic_string(); } }"),
    ("sanitizer", "  unsafe { new int(3); }"),
    ("sanitizer", "  { static int shared = 0; std2::thread t([]() safe { unsafe { note(++shared); } });\n"
                  "  unsafe { note(++shared); } }"),
    ("output", "  sink = 1;"),
    ("output", "  int x = 5; { D d{^const x}; }"),
    ("output", "  std2::panic(\"stop\");"),
    ("crash", "  unsafe { __builtin_trap(); }"),
]


class SelfTest(Batch):
    def generate(self):
        return [Program(i, i, "fn test%d() -> i32 { 0 }\n" % i,
                        "int test%d() safe {\n  int sink = 0;\n%s\n  return sink;\n}\n" % (i, text))
                for i, (_, text) in enumerate(FAULTS)] + [
            Program(len(FAULTS), len(FAULTS), "fn test%d() -> i32 { 0 }\n" % len(FAULTS),
                    "int test%d() safe { return 0; }\n" % len(FAULTS))]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--clang", required=True)
    ap.add_argument("--rustc", default="rustc")
    ap.add_argument("--out", default="build/run-diff")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--count", type=int, default=120)
    ap.add_argument("--jobs", type=int, default=4, help="batches at once, each with 4 compilers")
    ap.add_argument("--minutes", type=float, default=0, help="0 runs one batch")
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args()
    args.out = os.path.abspath(args.out)
    os.makedirs(os.path.join(args.out, "work"), exist_ok=True)

    if args.self_test:
        got = dict((seed, kind) for kind, seed in SelfTest(args, 0).go().saved)
        want = dict((i, kind) for i, (kind, _) in enumerate(FAULTS))
        for i in sorted(set(got) | set(want)):
            if got.get(i) != want.get(i):
                print("fault %d: expected %s, found %s" % (i, want.get(i), got.get(i)))
        print("self-test: %d of %d faults found" %
              (sum(got.get(i) == k for i, k in want.items()), len(want)))
        return 0 if got == want else 1

    totals, saved = {}, []
    deadline = time.monotonic() + args.minutes * 60
    seed = args.seed
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        running = set()
        while True:
            while len(running) < args.jobs and (seed == args.seed or time.monotonic() < deadline):
                running.add(pool.submit(Batch(args, seed).go))
                seed += args.count
            if not running:
                break
            done, running = concurrent.futures.wait(
                running, return_when=concurrent.futures.FIRST_COMPLETED)
            for batch in (f.result() for f in done):
                saved += batch.saved
                for name, n in batch.counts.items():
                    totals[name] = totals.get(name, 0) + n
            print("... " + ", ".join("%s %d" % item for item in totals.items()) +
                  ", saved %d, next seed %d" % (len(saved), seed), flush=True)
    for kind in sorted({k for k, _ in saved}):
        seeds = [s for k, s in saved if k == kind]
        print("%s: %d %s" % (kind, len(seeds), seeds[:40]))
    print("run-diff: %s" % ("nothing found" if not saved else "%d saved in %s" %
                            (len(saved), args.out)))
    return 1 if saved else 0


if __name__ == "__main__":
    sys.exit(main())
