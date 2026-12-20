# lit suite for the cppalliance/safe-cpp examples and std2 tests in
# third_party/safe-cpp, run against the Safe C++ compiler (%safecxx).
# The test format and the rules for each file's expected outcome are in
# safecxx_upstream.py.
#
# Parameters:
#   --param safecxx_flags="..."   extra compiler flags
#   --param upstream_strict=1     compile-fail output must match the upstream
#                                 (Circle) message, not just fail

import os
import shlex
import sys

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
os.environ["PYTHONPATH"] = os.pathsep.join(filter(None, [here, os.environ.get("PYTHONPATH")]))
import safecxx_upstream  # noqa: E402

# Reuse the parent suite's tool discovery (%safecxx, features), then
# re-point this suite at the upstream checkout.
lit_config.load_config(config, os.path.join(os.path.dirname(here), "lit.cfg.py"))

repo_root = os.path.dirname(os.path.dirname(here))
upstream = os.path.join(repo_root, "third_party", "safe-cpp")

config.name = "SafeCxx-upstream"
config.test_source_root = upstream
config.test_exec_root = os.path.join(repo_root, "build", "test", "upstream")
os.makedirs(config.test_exec_root, exist_ok=True)  # lit saves test timings here
config.excludes = ["docs", ".github", "lifetimes", "broken", "single-header", "src", "cmake"]

# Corrections to the upstream CMake registration, each justified by the draft.
OVERRIDES = {
    # Registered upstream as ordinary tests, but they index out of bounds on
    # purpose and draft.md shows them aborting with a panic.
    "proposal/subscript_array.cxx": "panic",
    "proposal/subscript_vector.cxx": "panic",
    # Deliberate difference from Circle: copying a mutable borrow reborrows
    # it, as in Rust. 'call(ref)' deduces T = int^/static with T: static, so
    # the reborrow of '*ref' lasts for 'static and the later 'call2(^x, ref)'
    # conflicts with it. Circle copies the borrow and accepts the file.
    "libsafecxx/test/ptr1.cxx": "fail",
    # Deliberate difference from upstream std2: box<T> copies with 'cpy' when
    # T does, as Rust's Box<T: Clone> is Clone. Each thread gets its own
    # copy of the string, so nothing is shared and the file runs.
    "libsafecxx/test/compile-fail/box_thread.cxx": "run",
    # Deliberate difference from upstream std2 (UNSAFE_AUDIT.md, B1): the
    # file passes current() a local char array with no terminator, which
    # file_name() then hands to printf's %s, an over-read. current() takes
    # names only as constants it can read to their terminator.
    "libsafecxx/test/source_location_test.cxx": "fail",
}

tests = safecxx_upstream.collect_tests(upstream, OVERRIDES)
if not tests:
    lit_config.note("third_party/safe-cpp not found; upstream suite is empty")

# Resolved by the parent config loaded above ($SAFECXX, --param safecxx, or
# the fork's build directory).
safecxx = config.safecxx
extra_flags = shlex.split(lit_config.params.get("safecxx_flags", ""))
# Set by the parent config loaded above.
capabilities = config.safecxx_capabilities

config.test_format = safecxx_upstream.UpstreamFormat(
    tests=tests,
    safecxx=safecxx,
    extra_flags=extra_flags,
    strict=lit_config.params.get("upstream_strict", "0") not in ("0", "", "false"),
    timeout=60,
    capabilities=capabilities,
)
