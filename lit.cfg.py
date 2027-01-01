# lit configuration for the Safe C++ conformance tests.
#
# The tests run in two layouts:
#   - in the project, where this directory is test/ beside the compiler fork
#     (llvm-project/), third_party/, apps/ and build/. The compiler, the
#     migration scripts and the headers come from the fork and its build.
#   - on their own, as a clone of the tests' repository. The compiler is named
#     with --param safecxx=PATH or $SAFECXX (a release package's bin/clang),
#     and the scripts and headers come from that package.
#
# Substitutions:
#   %circle   - Circle compiler ($CIRCLE, --param circle=PATH, or
#               third_party/circle/circle in the project).
#   %safecxx  - the Safe C++ compiler ($SAFECXX, --param safecxx=PATH, or
#               build/llvm-clang/bin/clang in the project when it has been
#               built). Tests that use it declare "REQUIRES: safecxx" and
#               report UNSUPPORTED until one of these exists.
#
# Other parameters: output=DIR (where tests write, see below), apps=DIR (the
# ported libraries), filecheck=PATH, and std, stdlib, std2, check and
# safecxx_flags, which are described where they are read.
#
# Run from the directory above this one:  lit -v test

import glob
import os
import shlex
import shutil
import subprocess
import sys

import lit.formats

# No core files: an assertion failure in the development compiler would
# otherwise dump a multi-gigabyte core per crashing test. Child processes
# inherit the limit from the lit process. Windows has no such limit to set.
try:
    import resource
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
except ImportError:
    pass

config.name = "SafeCxx"
config.test_format = lit.formats.ShTest(execute_external=False)
config.suffixes = [".cpp", ".test"]
config.excludes = ["Inputs"]

config.test_source_root = os.path.dirname(os.path.abspath(__file__))
repo_root = os.path.dirname(config.test_source_root)
# The fork's checkout beside this directory tells the two layouts apart.
fork_root = os.path.join(repo_root, "llvm-project")
in_project = os.path.isdir(os.path.join(fork_root, "clang"))
# Where tests write, and where the things built for them are (libc++, the
# Polonius checker): build/ in the project, Output/ in a clone on its own, or
# --param output=DIR.
build_root = lit_config.params.get("output")
if build_root:
    build_root = os.path.abspath(build_root)
    config.test_exec_root = build_root
elif in_project:
    build_root = os.path.join(repo_root, "build")
    config.test_exec_root = os.path.join(build_root, "test")
else:
    build_root = os.path.join(config.test_source_root, "Output")
    config.test_exec_root = build_root

# Forward the environment variables the tools need. The second group is what
# the compiler and the programs it builds need on Windows, where Microsoft's
# headers, libraries and linker are found through the environment.
for var in ("PATH", "HOME", "TMPDIR", "LD_LIBRARY_PATH",
            "SYSTEMROOT", "SYSTEMDRIVE", "TEMP", "TMP", "USERPROFILE",
            "INCLUDE", "LIB", "LIBPATH", "VCINSTALLDIR", "VCToolsInstallDir",
            "WindowsSdkDir", "WindowsSDKVersion", "UniversalCRTSdkDir",
            "UCRTVersion"):
    if var in os.environ:
        config.environment[var] = os.environ[var]

config.substitutions.append(("%python", shlex.quote(sys.executable)))

safecxx = lit_config.params.get("safecxx") or os.environ.get("SAFECXX")
if not safecxx and in_project:
    # The fork's build directory, when it has been built.
    built = os.path.join(build_root, "llvm-clang", "bin", "clang")
    if os.access(built, os.X_OK):
        safecxx = built
if safecxx:
    safecxx = os.path.abspath(safecxx)
    if not os.access(safecxx, os.X_OK) and shutil.which(safecxx + ".exe"):
        safecxx += ".exe"
config.safecxx = safecxx


def find_tool(name):
    """An LLVM tool: beside the compiler, where a release package and a build
    of the fork have it, or else on PATH."""
    if safecxx:
        path = shutil.which(os.path.join(os.path.dirname(safecxx), name))
        if path:
            return path
    return shutil.which(name)


filecheck = lit_config.params.get("filecheck") or find_tool("FileCheck")
if not filecheck:
    lit_config.fatal("FileCheck not found beside the compiler or on PATH; "
                     "install LLVM's tools or pass --param filecheck=PATH")
# Tests run in their own directories, so a relative path would not resolve.
filecheck = os.path.abspath(filecheck)
config.substitutions.append(("FileCheck", filecheck))
# Feature split-file: LLVM's tool that cuts one test file into several.
split_file = find_tool("split-file")
if split_file:
    config.available_features.add("split-file")
    config.substitutions.append(("split-file", split_file))

circle = lit_config.params.get("circle") or os.environ.get("CIRCLE")
if not circle and in_project:
    circle = os.path.join(repo_root, "third_party", "circle", "circle")
if circle and os.access(circle, os.X_OK):
    config.available_features.add("circle")
    config.substitutions.append(("%circle", circle))
else:
    lit_config.note("Circle not found; circle tests will be UNSUPPORTED")

if safecxx:
    if not os.access(safecxx, os.X_OK):
        lit_config.fatal("safecxx compiler is not executable: %s" % safecxx)
    config.available_features.add("safecxx")
    config.substitutions.append(("%safecxx", safecxx))
    # The compiler can be built without ClangIR.
    if subprocess.run([safecxx, "-fclangir", "-x", "c++", "-c", os.devnull, "-o", os.devnull],
                      capture_output=True).returncode == 0:
        config.available_features.add("clangir")
    # The compiler can be built without the static analyzer.
    if subprocess.run([safecxx, "-cc1", "-analyze", "-analyzer-checker=core", "-x", "c++", os.devnull],
                      capture_output=True).returncode == 0:
        config.available_features.add("static-analyzer")
    # --param std=c++26 compiles every test that names C++20 at another
    # standard, to find what a later one changes. The upstream tests take it
    # through --param safecxx_flags=-std=c++26, which follows their own flag.
    std = lit_config.params.get("std")
    if std:
        config.substitutions.append((r"-std=c\+\+20\b", "-std=" + std))
    # --param stdlib=libc++ runs the tests that use %safecxx with libc++ in
    # place of libstdc++. test/tools/build-libcxx.sh builds it. The output goes
    # to its own directory, so that both kinds of run can go on at once.
    stdlib = lit_config.params.get("stdlib", "libstdc++")
    if stdlib == "libc++":
        libcxx = os.path.join(build_root, "libcxx")
        if not glob.glob(os.path.join(libcxx, "lib", "libc++.so*")):
            lit_config.fatal("libc++ not found in %s; run test/tools/build-libcxx.sh" % libcxx)
        config.substitutions.append(("-lstdc\\+\\+", "-L{0} -Wl,-rpath,{0} -lc++ -lc++abi".format(
            os.path.join(libcxx, "lib"))))
        config.test_exec_root = config.test_exec_root.rstrip(os.sep) + "-libcxx"
        # A script stands for the compiler with its options, because some
        # tests pass %safecxx to a tool as the path of the compiler.
        os.makedirs(config.test_exec_root, exist_ok=True)
        wrapper = os.path.join(config.test_exec_root, "clang")
        with open(wrapper, "w") as f:
            f.write("#!/bin/sh\nexec %s -nostdinc++ -isystem %s \"$@\"\n" % (
                shlex.quote(safecxx),
                shlex.quote(os.path.join(libcxx, "include", "c++", "v1"))))
        os.chmod(wrapper, 0o755)
        config.substitutions = [
            (key, wrapper if key == "%safecxx" else value)
            for key, value in config.substitutions]
    elif stdlib != "libstdc++":
        lit_config.fatal("stdlib must be libstdc++ or libc++, not %s" % stdlib)
    config.available_features.add(stdlib)
    # --param std2=module runs the tests that include <std2.h> with the std2
    # module in its place: test/tools/std2-module-clang.py stands for the
    # compiler.
    std2 = lit_config.params.get("std2", "header")
    if std2 == "module":
        compiler = dict(config.substitutions)["%safecxx"]
        config.test_exec_root += "-module"
        os.makedirs(config.test_exec_root, exist_ok=True)
        wrapper = os.path.join(config.test_exec_root, "clang")
        with open(wrapper, "w") as f:
            f.write("#!/bin/sh\nexec %s %s %s %s \"$@\"\n" % tuple(map(shlex.quote, (
                sys.executable,
                os.path.join(config.test_source_root, "tools", "std2-module-clang.py"),
                compiler,
                os.path.join(config.test_exec_root, "std2")))))
        os.chmod(wrapper, 0o755)
        config.substitutions = [
            (key, wrapper if key == "%safecxx" else value)
            for key, value in config.substitutions]
    elif std2 != "header":
        lit_config.fatal("std2 must be header or module, not %s" % std2)
    config.available_features.add("std2-" + std2)
    # --param check=behaviour ignores the wording of errors: test/tools/
    # behaviour-compiler.py stands for the compiler and compares their lines.
    check = lit_config.params.get("check", "wording")
    if check == "behaviour":
        compiler = dict(config.substitutions)["%safecxx"]
        config.test_exec_root += "-behaviour"
        os.makedirs(config.test_exec_root, exist_ok=True)
        wrapper = os.path.join(config.test_exec_root, "clang")
        with open(wrapper, "w") as f:
            f.write("#!/bin/sh\nexec %s %s %s \"$@\"\n" % tuple(map(shlex.quote, (
                sys.executable,
                os.path.join(config.test_source_root, "tools", "behaviour-compiler.py"),
                compiler))))
        os.chmod(wrapper, 0o755)
        config.substitutions = [
            (key, wrapper if key == "%safecxx" else value)
            for key, value in config.substitutions]
    elif check != "wording":
        lit_config.fatal("check must be wording or behaviour, not %s" % check)
    # --param constexpr_trace=FILE has every compile add to FILE the functions
    # that constant expressions evaluated (-fsafecxx-constexpr-trace).
    # tools/constexpr-coverage.py compares the file with std2's constexpr
    # functions.
    trace = lit_config.params.get("constexpr_trace")
    if trace:
        compiler = dict(config.substitutions)["%safecxx"]
        config.test_exec_root += "-trace"
        os.makedirs(config.test_exec_root, exist_ok=True)
        wrapper = os.path.join(config.test_exec_root, "clang")
        with open(wrapper, "w") as f:
            f.write("#!/bin/sh\nexec %s -Xclang -fsafecxx-constexpr-trace=%s \"$@\"\n" % (
                shlex.quote(compiler), shlex.quote(os.path.abspath(trace))))
        os.chmod(wrapper, 0o755)
        config.substitutions = [
            (key, wrapper if key == "%safecxx" else value)
            for key, value in config.substitutions]
    # std2.h ships with the compiler's resource headers, so tests include
    # <std2.h> with no include path.
    try:
        resource_dir = subprocess.check_output(
            [safecxx, "-print-resource-dir"], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        resource_dir = ""
    #   %std2_module, the source of the std2 module that ships with them.
    config.substitutions.append(
        ("%std2_module", os.path.join(resource_dir, "include", "std2", "std2.cppm")))
    #   %std2_headers, the directory of the std2 headers: the fork's sources
    #   in the project, the compiler's own copy otherwise.
    #   %compat_headers, the directory of safecxx_compat.h, for tests that
    #   compile with other compilers. Not named %safecxx_..., because lit
    #   would substitute the %safecxx prefix first.
    headers = (os.path.join(fork_root, "clang", "lib", "Headers") if in_project
               else os.path.join(resource_dir, "include"))
    config.substitutions.append(("%std2_headers", os.path.join(headers, "std2")))
    config.substitutions.append(("%compat_headers", headers))
    # The migration tools built with the fork, next to it:
    #   %clang_tidy (feature clang-tidy), %clangd (feature clangd) and
    #   %clang_format (feature clang-format).
    for tool in ("clang-tidy", "clangd", "clang-format"):
        path = shutil.which(os.path.join(os.path.dirname(safecxx), tool))
        if path:
            config.available_features.add(tool)
            config.substitutions.append(("%" + tool.replace("-", "_"), path))
    #   %llvm_ar, the archiver built with the fork.
    llvm_ar = shutil.which(os.path.join(os.path.dirname(safecxx), "llvm-ar"))
    if llvm_ar:
        config.available_features.add("llvm-ar")
        config.substitutions.append(("%llvm_ar", llvm_ar))
    # Feature asan: the fork's resource directory has the AddressSanitizer
    # runtime (compiler-rt built with LLVM_ENABLE_RUNTIMES=compiler-rt).
    if resource_dir and glob.glob(os.path.join(resource_dir, "lib", "*", "libclang_rt.asan.a")):
        config.available_features.add("asan")
    # Feature ubsan: the UndefinedBehaviorSanitizer runtime, which compiler-rt
    # builds with the others.
    if resource_dir and glob.glob(os.path.join(resource_dir, "lib", "*", "libclang_rt.ubsan_standalone.a")):
        config.available_features.add("ubsan")
    # Feature tsan: the ThreadSanitizer runtime (COMPILER_RT_SANITIZERS_TO_BUILD
    # includes tsan).
    if resource_dir and glob.glob(os.path.join(resource_dir, "lib", "*", "libclang_rt.tsan.a")):
        config.available_features.add("tsan")
else:
    lit_config.note("SAFECXX not set; Safe C++ compiler tests will be UNSUPPORTED")

# The Python scripts that come with the compiler: in the fork's sources in the
# project, in share/safecxx/ of a release package otherwise. Each is a
# substitution; feature safecxx-scripts says that they were found.
#   %adapter_kit   - writes the C++ adapter kit and its Rust crate
#   %progress_tool - adds up how much of a code base is safe
#   %migrate_tool  - runs every automatic migration fix over a code base
#   %audit_tool    - lists a code base's unsafe regions for review
if in_project:
    scripts_dir = os.path.join(fork_root, "clang", "utils")
elif safecxx:
    scripts_dir = os.path.join(os.path.dirname(os.path.dirname(safecxx)), "share", "safecxx")
else:
    scripts_dir = None
scripts = (
    ("%adapter_kit", "safecxx-adapter-kit", "safecxx_adapter_kit.py"),
    ("%progress_tool", "safecxx-progress", "safecxx_progress.py"),
    ("%migrate_tool", "safecxx-migrate", "safecxx_migrate.py"),
    ("%audit_tool", "safecxx-unsafe-audit", "safecxx_unsafe_audit.py"),
)
if scripts_dir and all(os.path.isfile(os.path.join(scripts_dir, d, f)) for _, d, f in scripts):
    config.available_features.add("safecxx-scripts")
    for subst, directory, script in scripts:
        config.substitutions.append(
            (subst, shlex.quote(sys.executable) + " " + os.path.join(scripts_dir, directory, script)))
else:
    lit_config.note("the compiler's scripts were not found; their tests will be UNSUPPORTED")
# cargo (feature cargo), for building the Rust crate the adapter kit writes.
cargo = shutil.which("cargo", path=config.environment.get("PATH"))
if cargo:
    config.available_features.add("cargo")
    config.substitutions.append(("%cargo", cargo))
for var in ("CARGO_HOME", "RUSTUP_HOME", "RUSTUP_TOOLCHAIN"):
    if var in os.environ:
        config.environment[var] = os.environ[var]

# Feature pyyaml: the Python module %migrate_tool needs to run clang-tidy
# processes side by side.
try:
    import yaml  # noqa: F401
    config.available_features.add("pyyaml")
except ImportError:
    pass

# The check that clang-format keeps the meaning of dialect code
# (%format_check).
config.substitutions.append(
    ("%format_check", shlex.quote(sys.executable) + " " + os.path.join(
        config.test_source_root, "tools", "format-check.py")))

# The cross-check of the borrow checker against Polonius (%polonius_diff),
# and the Polonius checker it runs (%polonius_check, feature polonius) once it
# is built: CARGO_TARGET_DIR=<build_root>/polonius-check cargo build --release
# in tools/polonius-check.
config.substitutions.append(
    ("%polonius_diff", shlex.quote(sys.executable) + " " + os.path.join(
        config.test_source_root, "tools", "polonius-diff.py")))
polonius_check = os.path.join(build_root, "polonius-check", "release",
                              "polonius-check")
if os.access(polonius_check, os.X_OK):
    config.available_features.add("polonius")
    config.substitutions.append(("%polonius_check", polonius_check))

# The differential test of the borrow checker against rustc (%borrow_diff),
# and rustc itself (%rustc, feature rustc).
config.substitutions.append(
    ("%borrow_diff", shlex.quote(sys.executable) + " " + os.path.join(
        config.test_source_root, "tools", "borrow-diff.py")))
# The differential test of constant evaluation against rustc (%const_diff).
config.substitutions.append(
    ("%const_diff", shlex.quote(sys.executable) + " " + os.path.join(
        config.test_source_root, "tools", "const-diff.py")))
rustc = shutil.which("rustc", path=config.environment.get("PATH"))
if rustc:
    config.available_features.add("rustc")
    config.substitutions.append(("%rustc", rustc))

# Probe which parts of the dialect the compiler implements, and expose each as
# a feature (safecxx-safe, safecxx-borrow, safecxx-borrowck, ...) so tests for
# later phases are UNSUPPORTED rather than failing until those phases land.
sys.path.insert(0, os.path.join(config.test_source_root, "upstream"))
import safecxx_upstream  # noqa: E402

config.safecxx_capabilities = safecxx_upstream.probe_capabilities(
    safecxx,
    shlex.split(lit_config.params.get("safecxx_flags", "")),
)
for cap in config.safecxx_capabilities:
    config.available_features.add("safecxx-" + cap)
if safecxx:
    lit_config.note("Safe C++ capabilities: %s" % (", ".join(sorted(config.safecxx_capabilities)) or "none"))

# System compilers, for checking that code using the compatibility macros
# builds without the fork. Real binaries are preferred over ccache wrappers.
#   %system_gxx     - GCC (feature system-gxx); $SYSTEM_GXX overrides
#   %system_clangxx - an upstream Clang (feature system-clangxx); $SYSTEM_CLANGXX
#                     overrides. Never the fork itself.
def find_system_compiler(env_var, name):
    path = os.environ.get(env_var)
    if not path:
        for candidate in (os.path.join("/usr/bin", name), shutil.which(name)):
            if candidate and os.access(candidate, os.X_OK):
                path = candidate
                break
    if not path:
        return None
    if safecxx and os.path.realpath(path) == os.path.realpath(safecxx):
        return None
    return path

config.environment["CCACHE_DISABLE"] = "1"
for env_var, name, feature, subst in (
    ("SYSTEM_GXX", "g++", "system-gxx", "%system_gxx"),
    ("SYSTEM_CLANGXX", "clang++", "system-clangxx", "%system_clangxx"),
):
    compiler = find_system_compiler(env_var, name)
    if compiler:
        config.available_features.add(feature)
        config.substitutions.append((subst, compiler))
    else:
        lit_config.note("%s not found; %s tests will be UNSUPPORTED" % (name, feature))

# The ported libraries are separate checkouts that this repository does not
# track: apps/ in the project, or --param apps=DIR. A test of one requires
# the feature app-<directory name>, and is UNSUPPORTED when the checkout is
# absent. %apps is the directory.
apps_dir = lit_config.params.get("apps")
if apps_dir:
    apps_dir = os.path.abspath(apps_dir)
elif in_project:
    apps_dir = os.path.join(repo_root, "apps")
if apps_dir and os.path.isdir(apps_dir):
    config.substitutions.append(("%apps", apps_dir))
    for app in sorted(os.listdir(apps_dir)):
        if os.path.isdir(os.path.join(apps_dir, app)):
            config.available_features.add("app-" + app)
