# lit suite for the cppalliance/safe-cpp examples and std2 tests, run against
# the Safe C++ compiler (%safecxx). The checkout is third_party/safe-cpp in
# the project, or --param safe_cpp=DIR; without one the suite is empty.
# The test format and the rules for each file's expected outcome are in
# safecxx_upstream.py.
#
# Parameters:
#   --param safecxx_flags="..."   extra compiler flags
#   --param safe_cpp=DIR          the safe-cpp checkout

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
upstream = os.path.abspath(
    lit_config.params.get("safe_cpp")
    or os.path.join(repo_root, "third_party", "safe-cpp"))

config.name = "SafeCxx-upstream"
config.test_source_root = upstream
# Under the parent suite's output directory.
config.test_exec_root = os.path.join(config.test_exec_root, "upstream")
os.makedirs(config.test_exec_root, exist_ok=True)  # lit saves test timings here
config.excludes = ["docs", ".github", "lifetimes", "broken", "single-header", "src", "cmake"]

# Corrections to the upstream CMake registration, each justified by the draft.
OVERRIDES = {
    # Registered upstream as ordinary tests, but they index out of bounds on
    # purpose and draft.md shows them aborting with a panic.
    "proposal/subscript_array.cxx": "panic",
    "proposal/subscript_vector.cxx": "panic",
    # In draft.html but not in its CMakeLists.txt.
    "proposal/drop.cxx": "compile",
    "proposal/move.cxx": "compile",
    "proposal/mut.cxx": "compile",
    "proposal/mut2.cxx": "compile",
    "proposal/drop2.cxx": "fail",
    "proposal/get.cxx": "fail",
    "proposal/string_view1.cxx": "fail",
    # In the directory only.
    "proposal/divide_overflow.cxx": "panic",
    "proposal/subscript_slice.cxx": "panic",
    # Standard C++ with undefined behavior that draft.html shows; it still
    # compiles, and isn't run.
    "proposal/initlist0.cxx": "compile",
    "proposal/string_view0.cxx": "compile",
    # 'throw sv' of a view of a local string, outside a safe context (throwing
    # is unsafe in one). Circle requires a thrown value to outlive 'static;
    # the borrow checker here doesn't follow the unwinding that ends the string.
    "libsafecxx/test/compile-fail/throw1.cxx": "compile",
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

_CF = "libsafecxx/test/compile-fail/"

# The errors each "fail" test is rejected with, all of them required, so that a
# test can't pass because of an unrelated error.
REASONS = {
    "proposal/box.cxx": [r":9:\d+: error: cannot use uninitialized object 'p'",
                         r":21:\d+: error: cannot use 'p' .* after it was relocated"],
    "proposal/drop2.cxx": [r"error: 'x' goes out of scope while it is still borrowed",
                           r"function template specialization 'test<int, false>'"],
    "proposal/get.cxx": [r"error: 'y' goes out of scope while it is still borrowed"],
    "proposal/initlist1.cxx": [r":13:\d+: error: a temporary goes out of scope while it is still borrowed",
                               r":16:\d+: note: borrow later used here, through 'initlist'"],
    "proposal/iterator.cxx": [r"error: cannot mutably borrow 'vec' while it is borrowed"],
    # Circle's get<0>(&tup) takes a pointer; the standard library has no such
    # overload.
    "proposal/rel1.cxx": [r":13:\d+: error: no matching function for call to 'get'",
                          r":18:\d+: error: rel operand does not refer to an owned place",
                          r":21:\d+: error: rel operand does not refer to an owned place"],
    "proposal/safe.cxx": [r":17:\d+: error: no matching function for call to 'spawn'",
                          r"note: because 'safe\(.*\)' evaluated to false"],
    "proposal/string_view.cxx": [r"error: cannot drop 's2' while it is borrowed"],
    "proposal/string_view1.cxx": [r"error: cannot drop a temporary while it is borrowed"],
    "proposal/unsafe4.cxx": [r"error: calling constructor 'String', which is not 'safe'"],
    "proposal/view.cxx": [r"error: cannot write to 's' while it is borrowed"],
    "libsafecxx/test/ptr1.cxx": [r"error: cannot mutably borrow '\*ref' while it is mutably borrowed"],
    "libsafecxx/test/source_location_test.cxx": [r"error: no matching function for call to 'current'"],
    _CF + "arc1.cxx": [r"error: no viable overloaded '='"],
    _CF + "array1.cxx": [r"error: cannot write to 'i' while it is borrowed"],
    _CF + "box1.cxx": [r"error: no viable overloaded '='"],
    _CF + "box_incomplete.cxx": [r"error: cannot delete pointer to incomplete type 'incomplete'"],
    _CF + "cell1.cxx": [r"error: no viable overloaded '='"],
    _CF + "cell2.cxx": [r"error: no matching constructor for initialization of 'std2::cell<not_copy>'"],
    _CF + "cell3.cxx": [r"error: no matching constructor for initialization of 'std2::cell<not_copy>'"],
    _CF + "cell_box_uaf.cxx": [r"error: cannot drop 's2' while it is borrowed"],
    _CF + "manually_drop1.cxx": [r"error: no viable overloaded '='"],
    _CF + "mutex1.cxx": [r"error: no viable conversion from 'int' to 'std2::mutex<int>'"],
    _CF + "rc1.cxx": [r"error: no viable overloaded '='"],
    _CF + "ref_cell1.cxx": [r"error: no viable overloaded '='"],
    _CF + "thread1.cxx": [r"error: no matching constructor for initialization of 'std2::thread'"],
    _CF + "thread2.cxx": [r"error: no matching constructor for initialization of 'std2::thread'"],
    _CF + "thread3.cxx": [r"error: no matching constructor for initialization of 'std2::thread'"],
    _CF + "thread4.cxx": [r"error: 'x' goes out of scope while it is still borrowed"],
    _CF + "unsafe_cell1.cxx": [r"error: no viable overloaded '='"],
    _CF + "vector1.cxx": [r"error: 'buf' goes out of scope while it is still borrowed"],
    # These are rejected before the borrow error they are about: the types can't
    # be default-constructed or converted to implicitly here, and throwing is
    # unsafe. test/std2 has the borrow errors.
    _CF + "mutex2.cxx": [r"error: no viable conversion from 'int' to 'std2::mutex<int>'"],
    _CF + "ref_cell2.cxx": [r"error: throwing an exception is unsafe in a safe context"],
    _CF + "string_view1.cxx": [r"error: call to deleted constructor of 'std2::string_view'"],
    _CF + "vector2.cxx": [r"error: no matching constructor for initialization of 'std2::slice_iterator<int>'"],
    _CF + "unsafe/asm.cxx": [r"error: inline assembly is unsafe in a safe context"],
    _CF + "unsafe/global_mutable.cxx": [r"error: naming a mutable variable with static or thread storage duration is unsafe"],
    _CF + "unsafe/object_mutable.cxx": [r"error: naming a mutable member of a const object is unsafe"],
    _CF + "unsafe/pointer_dereference.cxx": [r"error: dereferencing a pointer is unsafe in a safe context"],
    _CF + "unsafe/pointer_difference.cxx": [r"error: pointer difference is unsafe in a safe context"],
    _CF + "unsafe/pointer_offset.cxx": [r"error: pointer arithmetic is unsafe in a safe context"],
    _CF + "unsafe/pointer_unsafe.cxx": [r"error: dereferencing a pointer is unsafe in a safe context",
                                        r"error: pointer arithmetic is unsafe in a safe context",
                                        r"error: relational comparison of pointers is unsafe in a safe context"],
    _CF + "unsafe/union.cxx": [r"error: accessing a union member is unsafe in a safe context"],
    _CF + "unsafe/unsafe_function.cxx": [r"error: calling 'f', which is not 'safe', is unsafe"],
}

tests = safecxx_upstream.collect_tests(upstream, OVERRIDES, REASONS)
if not tests:
    lit_config.note("no safe-cpp checkout at %s; upstream suite is empty" % upstream)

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
    timeout=60,
    capabilities=capabilities,
)
