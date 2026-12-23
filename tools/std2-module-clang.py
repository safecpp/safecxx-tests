#!/usr/bin/env python3
"""The Safe C++ compiler with std2 as a module, for `lit --param std2=module`.

Usage: std2-module-clang.py CLANG CACHE_DIR [clang arguments]

Runs CLANG with the arguments, and with an include directory in front whose
<std2.h> is `import std2;` after the standard headers that std2 includes. The
parts, such as <std2/core.h>, stay the real headers. A test written for the
header then runs against the module. The module is built once for each set of
options that affect it, and kept in CACHE_DIR; its object file is added when
the command links.
"""

import fcntl
import hashlib
import os
import re
import subprocess
import sys

clang, cache, args = sys.argv[1], sys.argv[2], sys.argv[3:]

NO_LINK = {"-c", "-S", "-E", "-fsyntax-only", "--precompile", "-emit-pch", "-M", "-MM",
           "-print-resource-dir", "--version", "-###"}


def module_options():
    """The options that change the language, the target or the code."""
    options = []
    skip = False
    for i, arg in enumerate(args):
        if skip:
            skip = False
        elif arg == "-isystem":
            options += args[i:i + 2]
            skip = True
        elif arg in ("-o", "-I", "-D", "-U", "-x", "-include", "-Xclang", "-mllvm"):
            skip = True
        elif arg == "-fsyntax-only" or arg.startswith(("-fmodule", "-fdiagnostics", "-ferror",
                                                       "-fsafecxx-port-report", "-fcolor")):
            pass
        elif arg.startswith(("-std=", "-O", "-f", "-m", "-g", "-nostd", "--target=")):
            options.append(arg)
    return options


def uses_std2():
    return any(arg.endswith((".cpp", ".cxx", ".cc", ".h", ".hpp")) and os.path.isfile(arg) and
               re.search(r"#\s*include\s*<std2\.h>", open(arg, errors="replace").read())
               for arg in args)


def build(options):
    """The directory with the module for these options, built if needed."""
    resource = subprocess.check_output([clang, "-print-resource-dir"], text=True).strip()
    std2 = os.path.join(resource, "include", "std2")
    inputs = [__file__, clang] + sorted(os.path.join(std2, name) for name in os.listdir(std2))
    key = hashlib.sha256("\0".join(
        [f"{name} {os.stat(name).st_mtime_ns}" for name in inputs] + options).encode())
    directory = os.path.join(cache, key.hexdigest()[:16])
    os.makedirs(os.path.join(directory, "include"), exist_ok=True)
    with open(os.path.join(directory, "lock"), "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if os.path.exists(os.path.join(directory, "done")):
            return directory
        source = os.path.join(std2, "std2.cppm")
        pcm, obj = (os.path.join(directory, name) for name in ("std2.pcm", "std2.o"))
        subprocess.run([clang, "-xc++-module", *options, "--precompile", source, "-o", pcm],
                       check=True)
        subprocess.run([clang, *options, "-c", pcm, "-o", obj], check=True)
        fragment = open(source).read().split("\nmodule;", 1)[1].split("\nexport module", 1)[0]
        header = "#pragma once\n#pragma clang system_header\n%s\nimport std2;\n" % "\n".join(
            line for line in fragment.splitlines() if line.startswith("#include"))
        with open(os.path.join(directory, "include", "std2.h"), "w") as f:
            f.write(header)
        open(os.path.join(directory, "done"), "w").close()
    return directory


if uses_std2():
    directory = build(module_options())
    extra = ["-I", os.path.join(directory, "include"),
             "-fmodule-file=std2=" + os.path.join(directory, "std2.pcm")]
    if not NO_LINK & set(args):
        # Before the arguments, because '-x' and the libraries apply to what
        # follows them.
        extra.append(os.path.join(directory, "std2.o"))
    args = extra + args
os.execv(clang, [clang] + args)
