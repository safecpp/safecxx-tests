"""lit test format for the cppalliance/safe-cpp files in third_party/safe-cpp.

Lives in its own module, not in lit.cfg.py, because lit pickles the test
format to send it to worker processes, and classes defined inside a config
file cannot be unpickled there.

Test kinds (see collect_tests):
  run           compile and link, run, expect exit status 0
  panic         compile and link, run, expect a non-zero exit status
  compile       compile only, expect success
  fail          compile only, expect failure; in strict mode the output must
                also match the upstream (Circle) message
  unclassified  present upstream but not registered in its CMake; reported as
                UNSUPPORTED until given a kind in the overrides
  legacy        standard C++ without #feature on safety (a demonstration of
                the bug, not a Safe C++ test); reported as UNSUPPORTED
"""

import os
import re
import subprocess

import lit.formats
import lit.Test
import lit.util
from lit.TestRunner import getTempPaths


# Language capabilities. A test runs only when the compiler has every
# capability the test file uses; otherwise it is UNSUPPORTED. Without this a
# compile-fail test would "pass" just because the compiler can't parse the
# dialect yet. Each probe is a minimal program that must compile.
PROBES = {
    "safe": "#feature on safety\nvoid f() safe { unsafe { } }\n",
    "borrow": "#feature on safety\nvoid f() safe { int x = 0; int^ p = ^x; (void)p; }\n",
    "rel": "#feature on safety\nvoid f() safe { int x = 1; int y = rel x; drp y; }\n",
    "mut": "#feature on safety\nvoid f() safe { int x = 1; mut x = 2; }\n",
    "unsafe-type": "#feature on safety\nint x;\nint* unsafe p = &x;\n",
    "lifetime": "#feature on safety\nvoid f/(a)(int^/a x) safe { (void)x; }\n",
    "slice": ("#feature on safety\n"
              "void f() safe { int a[2] { }; [int; dyn]^ s = ^a; (void)s; }\n"),
    "addr": "#feature on safety\nvoid g();\nvoid f() { void(*p)() = addr g; (void)p; }\n",
    "choice": ("#feature on safety\nchoice C { A, B };\n"
               "int f(C c) safe { return match(c) { .A => 1; .B => 2; }; }\n"),
    "std2": "#feature on safety\n#include <std2.h>\nint main() safe { std2::vector<int> v { }; return 0; }\n",
    # Circle's member pack declarations: 'Ts... members;'.
    "member-pack": ("#feature on safety\n"
                    "template<class... Ts> struct S { Ts... m; int f() const { return (0 + ... + m); } };\n"
                    "int g() { S<int, long> s { 1, 2 }; return s.f(); }\n"),
}

# Capabilities shown by rejecting a program: present when the program fails to
# compile while the listed prerequisite capabilities are present.
REJECT_PROBES = {
    "borrowck": (["borrow"],
                 "#feature on safety\nvoid f() safe { int x = 0; int^ a = ^x; int^ b = ^x; *a = 1; }\n"),
}

# The names Circle declares without an #include (see the header).
CIRCLE_PRELUDE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "circle-prelude.h")

_COMMENTS = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)


def required_capabilities(source_text):
    """Capabilities a test file needs, judged from the constructs it uses."""
    code = _COMMENTS.sub("", source_text)
    needs = set()
    if re.search(r"\b(safe|unsafe)\b", code):
        needs.add("safe")
    if re.search(r"[\w>)\]]\s*\^|\^\s*(const\b|[A-Za-z_(])", code):
        needs.add("borrow")
    if re.search(r"\b(rel|drp)\b", code):
        needs.add("rel")
    if re.search(r"\bmut\b", code):
        needs.add("mut")
    # The 'unsafe' type qualifier: 'Vec<unsafe String>', 'T* unsafe p'.
    if re.search(r"(<|[*&]|\bconst|\bvolatile)\s*unsafe\b", code):
        needs.add("unsafe-type")
    # Lifetime parameters and arguments: 'f/(a)', '/(where ...)', '^/a'.
    if re.search(r"/\s*\(\s*(where\b|[A-Za-z_]\w*\s*[,)])|\^\s*/\s*[A-Za-z_]", code):
        needs.add("lifetime")
    if re.search(r";\s*dyn\s*\]", code):
        needs.add("slice")
    if re.search(r"\baddr\b", code):
        needs.add("addr")
    if re.search(r"\b(choice|match)\b", code):
        needs.add("choice")
    if re.search(r"\b\w+\s*\.\.\.\s+\w+\s*;", code):
        needs.add("member-pack")
    # Names in std2 need the std2 header, unless the file declares them.
    if re.search(r"#\s*include\s*<std2\.h>", code) or (
            re.search(r"\bstd2::", code) and not re.search(r"\bnamespace\s+std2\b", code)):
        needs.add("std2")
    return needs


def probe_capabilities(safecxx, extra_flags, timeout=60):
    """Capabilities of the compiler, from PROBES and REJECT_PROBES (-fsyntax-only)."""
    caps = set()
    if not safecxx:
        return caps

    def compiles(program):
        cmd = [safecxx, "-std=c++20", "-fsyntax-only"] + extra_flags + ["-x", "c++", "-"]
        try:
            proc = subprocess.run(cmd, input=program, capture_output=True, text=True, timeout=timeout)
        except (OSError, subprocess.TimeoutExpired):
            return None
        return proc.returncode == 0

    for name, program in PROBES.items():
        if compiles(program):
            caps.add(name)
    for name, (prereqs, program) in REJECT_PROBES.items():
        if caps.issuperset(prereqs) and compiles(program) is False:
            caps.add(name)
    return caps


def _read(path):
    try:
        with open(path, encoding="utf-8") as f:
            return f.read()
    except OSError:
        return ""


def collect_tests(upstream, overrides, reasons):
    """Map path-in-suite ("proposal/box.cxx") -> (kind, reasons, extra_sources).

    reasons are the errors a "fail" test is rejected with: one regular
    expression for each, all of which must match."""
    tests = {}
    if not os.path.isdir(upstream):
        return tests
    lib_test_dir = os.path.join(upstream, "libsafecxx", "test")
    abort_handler = os.path.join(lib_test_dir, "compile-fail", "abort_handler.cxx")

    # proposal/: kinds come from the add_* calls in proposal/CMakeLists.txt.
    prop_cmake = _read(os.path.join(upstream, "proposal", "CMakeLists.txt"))
    kinds = {"add_safecxx_test": "run", "add_safecxx_library": "compile", "add_compile_fail": "fail"}
    registered = {
        name: kinds[fn]
        for fn, name in re.findall(
            r"^\s*(add_safecxx_test|add_safecxx_library|add_compile_fail)\((\w+)\)", prop_cmake, re.M)
    }
    for fname in sorted(os.listdir(os.path.join(upstream, "proposal"))):
        if fname.endswith(".cxx"):
            tests["proposal/" + fname] = (registered.get(fname[:-4], "unclassified"), [], [])

    # libsafecxx/test/: every top-level .cxx is a runtime test.
    for fname in sorted(os.listdir(lib_test_dir)):
        if fname.endswith(".cxx"):
            tests["libsafecxx/test/" + fname] = ("run", [], [])

    # compile-fail/: kinds from the safe_cxx_compile_fail_test calls.
    lib_cmake = _read(os.path.join(lib_test_dir, "CMakeLists.txt"))
    rejected = set(re.findall(r'^\s*safe_cxx_compile_fail_test\((\w+)\s', lib_cmake, re.M))
    cf_dir = os.path.join(lib_test_dir, "compile-fail")
    for fname in sorted(os.listdir(cf_dir)):
        stem, ext = os.path.splitext(fname)
        if ext != ".cxx" or fname == "abort_handler.cxx":
            continue
        rel = "libsafecxx/test/compile-fail/" + fname
        tests[rel] = ("fail" if stem in rejected else "unclassified", [], [])
    for fname in sorted(os.listdir(os.path.join(cf_dir, "unsafe"))):
        if fname.endswith(".cxx"):
            tests["libsafecxx/test/compile-fail/unsafe/" + fname] = ("fail", [], [])
    for fname in sorted(os.listdir(os.path.join(cf_dir, "panic"))):
        if fname.endswith(".cxx"):
            tests["libsafecxx/test/compile-fail/panic/" + fname] = ("panic", [], [abort_handler])

    # Files that never enable safety are standard C++ demonstrations of the
    # bugs Safe C++ prevents; any compiler "passes" them.
    for rel, (kind, _, extra) in list(tests.items()):
        if "#feature on safety" not in _read(os.path.join(upstream, rel)):
            tests[rel] = ("legacy", [], extra)

    for rel, kind in overrides.items():
        if rel in tests:
            _, _, extra = tests[rel]
            tests[rel] = (kind, [], extra)
    for rel, (kind, _, extra) in list(tests.items()):
        if kind == "fail":
            tests[rel] = (kind, reasons.get(rel, []), extra)
    return tests


class UpstreamFormat(lit.formats.base.TestFormat):
    def __init__(self, tests, safecxx, extra_flags, timeout, capabilities):
        self.tests = tests
        self.capabilities = capabilities
        self.safecxx = safecxx
        self.extra_flags = extra_flags
        self.timeout = timeout

    def getTestsInDirectory(self, testSuite, path_in_suite, litConfig, localConfig):
        rel_dir = "/".join(path_in_suite)
        for rel in sorted(self.tests):
            if os.path.dirname(rel) == rel_dir:
                yield lit.Test.Test(testSuite, tuple(rel.split("/")), localConfig)

    def _exec(self, cmd, cwd):
        try:
            out, err, code = lit.util.executeCommand(cmd, cwd=cwd, timeout=self.timeout)
        except lit.util.ExecuteCommandTimeoutException as e:
            return e.out + e.err + "\n[timed out after %ds]" % self.timeout, None
        return out + err, code

    def execute(self, test, litConfig):
        rel = "/".join(test.path_in_suite)
        kind, reasons, extra = self.tests[rel]
        if kind == "unclassified":
            return lit.Test.UNSUPPORTED, "not registered in the upstream CMake; classify it in OVERRIDES"
        if kind == "legacy":
            return lit.Test.UNSUPPORTED, "standard C++ demonstration (no #feature on safety), not a Safe C++ test"
        if not self.safecxx:
            return lit.Test.UNSUPPORTED, "SAFECXX not set"

        src = test.getSourcePath()
        missing = sorted(required_capabilities(_read(src)) - self.capabilities)
        if missing:
            return lit.Test.UNSUPPORTED, "compiler lacks: " + ", ".join(missing)
        tmp_dir, tmp_base = getTempPaths(test)
        os.makedirs(tmp_dir, exist_ok=True)

        flags = ["-std=c++20", "-include", CIRCLE_PRELUDE, "-I", os.path.dirname(src)]
        flags += self.extra_flags

        if kind in ("compile", "fail"):
            cmd = [self.safecxx] + flags + ["-c", src, "-o", tmp_base + ".o"]
            output, code = self._exec(cmd, tmp_dir)
            report = "$ %s\n%s" % (" ".join(cmd), output)
            if code is None:
                return lit.Test.FAIL, report
            if kind == "compile":
                return (lit.Test.PASS if code == 0 else lit.Test.FAIL), report
            if code == 0:
                return lit.Test.FAIL, report + "\nexpected compilation to fail"
            # A compiler without the safety feature also fails, for the wrong
            # reason; that must not count as a pass.
            if "invalid preprocessing directive" in output:
                return lit.Test.FAIL, report + "\nfailed only because #feature is not recognized"
            # So does one that crashes, or that rejects something else.
            if "PLEASE submit a bug report" in output:
                return lit.Test.FAIL, report + "\nthe compiler crashed"
            if not reasons:
                return lit.Test.FAIL, report + "\nno expected error: add it to REASONS in lit.cfg.py"
            for reason in reasons:
                if not re.search(reason, output):
                    return lit.Test.FAIL, report + "\nexpected an error matching: %s" % reason
            return lit.Test.PASS, report

        exe = tmp_base + ".exe"
        # The g++ driver mode links the C++ standard library, like clang++.
        cmd = [self.safecxx, "--driver-mode=g++"] + flags + [src] + extra + ["-pthread", "-o", exe]
        output, code = self._exec(cmd, tmp_dir)
        report = "$ %s\n%s" % (" ".join(cmd), output)
        if code != 0:
            return lit.Test.FAIL, report + "\ncompilation failed"
        output, code = self._exec([exe], tmp_dir)
        report += "\n$ %s\n%s" % (exe, output)
        if code is None:
            return lit.Test.FAIL, report
        if kind == "run":
            return (lit.Test.PASS if code == 0 else lit.Test.FAIL), report
        if code == 0:
            return lit.Test.FAIL, report + "\nexpected a panic (non-zero exit)"
        return lit.Test.PASS, report
