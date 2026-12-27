#!/usr/bin/env python3
"""Checks what a Safe C++ compiler accepts and refuses, not how it says so.

Usage: behaviour-compiler.py COMPILER [compiler arguments]
       behaviour-compiler.py --list DIRECTORY...

The first form stands for the compiler in `lit --param check=behaviour`. A
command with Clang's -verify runs COMPILER without it, and passes if the
compiler gives errors on exactly the lines with an expected-error; their
wording and number, and all warnings and notes, are ignored. Other commands
run unchanged. COMPILER needs GCC's command line and `file:line: error:`
messages.

The second form prints the tests that depend on nothing else of Clang: no
other -Xclang options, no output of the compiler compared with text, and no
other tools. To test a compiler that isn't Clang:

  lit --param safecxx=PATH --param check=behaviour \\
      $(test/tools/behaviour-compiler.py --list test)
"""

import os
import re
import subprocess
import sys

VERIFY = re.compile(r"-verify(-ignore-unexpected)?(=.*)?$")
CLANG_ONLY = re.compile(
    r"-Xclang|-mllvm|-emit-llvm|-ast-|-fdiagnostics-|-fsafecxx-port-report|-ftime-|-###|"
    r"%(?!safecxx\b|std2_module\b|s\b|S\b|t\b|T\b|%)\w+")
ERROR = re.compile(r"(?P<file>[^\s:][^:]*):(?P<line>\d+):(?:\d+:)? (?:fatal |internal compiler )?error: ")
LINE_MARKER = re.compile(r'#\s*(?:line )?(\d+) "((?:[^"\\]|\\.)*)"')


def run_lines(path):
    """The RUN commands of a test, with their continuations joined."""
    commands, current = [], ""
    for line in open(path, errors="replace"):
        m = re.search(r"\bRUN:\s*(.*)", line)
        if not m:
            continue
        current += m.group(1).rstrip()
        if current.endswith("\\"):
            current = current[:-1] + " "
        else:
            commands.append(current)
            current = ""
    return commands


def is_portable(path):
    commands = run_lines(path)
    if not any("%safecxx" in c for c in commands):
        return False
    messages = set()  # Files that hold what the compiler printed.
    for command in commands:
        command = re.sub(r"-Xclang\s+-verify\S*", "", command)
        if CLANG_ONLY.search(command):
            return False
        for part in re.split(r"&&|;", command):
            compiles = "%safecxx" in part
            if compiles and "|" in part:
                return False
            if compiles:
                messages.update(re.findall(r"(?<![-\w])2?&?>\s*(%\S+)", part))
            elif any(re.search(re.escape(name) + r"(\s|$)", part) for name in messages):
                return False
    return True


def list_tests(directories):
    for directory in directories:
        for root, dirs, files in os.walk(directory):
            dirs[:] = sorted(d for d in dirs if d != "Inputs")
            for name in sorted(files):
                path = os.path.join(root, name)
                if name.endswith(".cpp") and is_portable(path):
                    print(path)


def on_directives(directive, files):
    """The expectations on the lines of preprocessing directives, which -E drops.
    Whether `#if` selects the line isn't known, so in a file that has one they
    are allowed but not needed."""
    found = []
    for file in files:
        if not os.path.isfile(file):
            continue
        lines = open(file, errors="replace").read().splitlines()
        conditional = any(re.match(r"\s*#\s*if", text) for text in lines)
        for number, text in enumerate(lines, 1):
            if re.match(r"\s*#", text):
                found += [(file, number, m.group("at"),
                           "0+" if conditional else m.group("count") or "1")
                          for m in directive.finditer(text)]
    return found


def expectations(text, prefixes):
    """From `-E -C` output: {(file, line): needed} and whether an error with no
    line is expected (None if not, else whether it is needed)."""
    directive = re.compile(
        r"(?<![\w-])(?:%s)-error(?:-re)?(?:@(?P<at>[^\s{]+))?\s*(?P<count>\d+(?:-\d+|\+)?|[*+])?\s*\{\{"
        % "|".join(map(re.escape, prefixes)))
    places, found, files = {}, [], set()
    file, line = "", 0
    for raw in text.splitlines():
        m = LINE_MARKER.match(raw)
        if m:
            line, file = int(m.group(1)), os.path.realpath(m.group(2))
            files.add(file)
            continue
        for m in re.finditer(r"//.*?(#[A-Za-z_][\w-]*)", raw):
            places[m.group(1)] = (file, line)
        for m in directive.finditer(raw):
            found.append((file, line, m.group("at"), m.group("count") or "1"))
        line += 1
    found += on_directives(directive, sorted(files))
    lines, anywhere = {}, None
    for file, line, at, count in found:
        needed = not re.match(r"0|\*", count)
        if at is None:
            place = (file, line)
        elif at.startswith("#"):
            place = places[at]
        elif re.fullmatch(r"[+-]\d+", at):
            place = (file, line + int(at))
        elif at.isdigit():
            place = (file, int(at))
        else:
            anywhere = bool(anywhere) or needed
            continue
        lines[place] = lines.get(place, False) or needed
    return lines, anywhere


def verify(compiler, args, prefixes):
    # Before anything else, the text that these options select.
    scan, skip = [], False
    for arg in args:
        if skip:
            skip = False
        elif arg == "-o":
            skip = True
        elif arg not in ("-c", "-S", "-fsyntax-only"):
            scan.append(arg)
    text = subprocess.run([compiler, "-E", "-C", *scan], stdout=subprocess.PIPE,
                          stderr=subprocess.DEVNULL, text=True, errors="replace").stdout
    expected, anywhere = expectations(text, prefixes)

    # Both stop after some number of errors by default, or in the test's options.
    version = subprocess.run([compiler, "--version"], stdout=subprocess.PIPE, text=True).stdout
    args = [arg for arg in args if not arg.startswith("-ferror-limit=")]
    args.append("-ferror-limit=0" if "clang" in version else "-fmax-errors=0")
    result = subprocess.run([compiler, *args], stderr=subprocess.PIPE,
                            text=True, errors="replace")
    if result.returncode < 0 or "internal compiler error" in result.stderr:
        sys.stderr.write(result.stderr)
        return "the compiler crashed"
    seen = {(os.path.realpath(m.group("file")), int(m.group("line")))
            for m in map(ERROR.match, result.stderr.splitlines()) if m}
    problems = ["%s:%d: expected an error" % place
                for place, needed in sorted(expected.items()) if needed and place not in seen]
    extra = sorted(seen - set(expected))
    if anywhere is None:
        problems += ["%s:%d: unexpected error" % place for place in extra]
    elif anywhere and not extra:
        problems.append("expected an error outside the lines of the test")
    if (result.returncode != 0) != bool(seen):
        problems.append("exit code %d with %d lines of errors" % (result.returncode, len(seen)))
    if problems:
        # First, because lit shows only the start of long output.
        problems += ["", result.stderr]
    return "\n".join(problems)


def main():
    if sys.argv[1] == "--list":
        list_tests(sys.argv[2:])
        return 0
    compiler, args, prefixes = sys.argv[1], [], []
    i = 2
    verifying = False
    while i < len(sys.argv):
        arg = sys.argv[i]
        m = VERIFY.match(sys.argv[i + 1]) if arg == "-Xclang" and i + 1 < len(sys.argv) else None
        if m:
            i += 1
            if not m.group(1):
                verifying = True
                prefixes += m.group(2)[1:].split(",") if m.group(2) else ["expected"]
        else:
            args.append(arg)
        i += 1
    if not verifying:
        os.execvp(compiler, [compiler] + args)
    problems = verify(compiler, args, prefixes)
    if problems:
        print(problems, file=sys.stderr)
    return 1 if problems else 0


sys.exit(main())
