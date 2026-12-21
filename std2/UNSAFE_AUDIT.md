# Audit of the unsafe code in std2

Audited 2026-12-19, by reading. Nothing here was compiled or run while the
audit was written; the tests under `audit/` are what confirms or refutes each
finding.

## Verified

Each finding was then checked against the built fork the same day, with the
tests under `audit/` and with probes that turn a defect into a memory error
(`build/probes/audit/`). Each defect test asserts the correct behaviour. All
the defects, and S1, were fixed on 2026-12-20 (see *Fixes*), and every test
under `audit/` passes. The line numbers below are those of the audited
headers.

| Id | Result |
|---|---|
| B1 | Confirmed, memory error in safe code. `operator""sv2(p, 8)` called by name with `p` from a dropped string: ASan heap-use-after-free in `basic_string_view::verify_utf`. |
| B2 | Confirmed. `cpy` of a `slice_iterator<int>` compiles, and the two copies yield two live `int^` to the same element (a write through one is read through the other). |
| B3 | Confirmed. UBSan: store to a misaligned address for an `alignas(4096)` element (core.h 3150). |
| B4 | Confirmed, memory error in safe code. `cell<vector<int>^>`: two `get()`s, an element borrow through one, pushes through the other: ASan heap-use-after-free. |
| B5 | Partly. `std2::swap` of a legacy self-referential class is already refused (the `rel` rule fires inside the template); `std2::replace` and vector growth are not. Reaching them needs the legacy class's constructor, which is not `safe`, so it is silent corruption in mixed code, as `rel` was, not a hole in safe code. |
| B6 | Confirmed: `to_string` of 2^100 as `__int128` gives the wrong text. |
| B7 | Confirmed, memory error in safe code. Two copies of one `ref_mut`, an element borrow through the first, pushes through the second: ASan heap-use-after-free. |
| B8 | Confirmed as undefined behaviour reachable from safe code: UBSan reports the signed overflow of the count after 2^31 `forget(cpy r)` (half a second at -O1). At -O2 without the check the loop is optimized away, so the test is built with it. |
| B9 | Confirmed, memory error in safe code. `cpy` of an `into_iterator<string>`: ASan reports the double free in `~into_iterator`. |
| S1 | Not probed; fixed by constraining `atomic` (see *Fixes*). |

The tests for two sites that were judged OK pass: `arc-get-mut-run.cpp` and
`self-push-run.cpp`.

Scope: the std2 that ships with the fork and that the suite includes,
`llvm-project/clang/lib/Headers/std2/` (`core.h` 6,446 lines, `sync.h` 945,
`format.h` 159, `interop.h` 54). `third_party/safe-cpp/.../std2.h` is the
upstream header it was derived from. The fork's copy fixes several of the
upstream defects seen while reading the upstream header:
- `atomic::load` had no `return`.
- `fetch_add` returned the new value.
- `shared_mutex` was `sync` when `T` was only `send`.
- `%.*s` was given a `size_t`.
- `memcpy` was called with a null pointer for an empty string.
- `to_string` of a `long double` overflowed its buffer.

A "site" is one `unsafe` block, one `unsafe`-qualified member, one
`__rel_read`/`__rel_write`, or one tight group of them serving a single
invariant.

What safe code may do, which the verdicts depend on:
- **Raw pointers.** Safe code may create and pass raw pointers (`nullptr`,
  `addr x`, array decay, `box::get`, `string::data`). It may not dereference
  them, do arithmetic on them, or compare them with `<`.
- **Copies.** `cpy x` calls any copy constructor, including the implicit one
  of a class that declares none.
- **Borrow copy constructors.** A declared `X(const X^)`, even a constrained
  or deleted one, suppresses the implicit copy.
- **`forget`.** `forget` is safe.
- **Panics.** Panics abort; std2 never unwinds by itself.

## Summary

| Verdict | Sites | Distinct defects |
|---|---|---|
| OK | 27 | |
| BUG | 14 | 9 (B1–B9; B6 is wrong output, not memory) |
| SUSPECT | 1 | 1 (S1) |
| Total | 42 | |

A site is counted as BUG when a defect is reachable through it, even if the
defect's root lies in a helper (sites 23 and 29 free storage that site 6
allocated). Site 25 is counted OK because its only defect lives in
`swap_elements` (site 11).

| Id | Defect | Where | Test |
|---|---|---|---|
| B1 | `safe` functions that dereference a raw pointer argument: `operator""sv2`, `operator""s2`, and `source_location::current`, whose pointers `panic` prints with `%s` | core.h 117–157, 212–230, 637–663, 677–694, 746–763, 2007–2033 | `audit/raw-pointer-params.fail.cpp` |
| B2 | `slice_iterator<T>` for a mutable `T` is trivially copyable: two copies yield two `T^` to each element | core.h 1077–1114 | `audit/iterator-copies.fail.cpp` |
| B3 | `allocate_array` ignores `alignof(T)`: `vector`, `deque` and `into_iterator` storage for an over-aligned `T` is misaligned; `box::into_inner` frees an aligned `new` with unaligned `::operator delete` | core.h 719–724, 1453–1458, 2723, 2786, 2982–2990, 3127–3139, 4867, 4982–4994 | `audit/over-aligned-run.cpp` |
| B4 | `cell<T>` accepts a mutable borrow `T`: a borrow type is scalar, so trivially copyable, and `get()` hands out copies of a unique `T^` | core.h 1470–1498 | `audit/cell-of-mutable-borrow.fail.cpp` |
| B5 | Generic relocation (`swap`, `replace`, `exchange`, `swap_elements`, vector/deque storage moves, `box::into_inner`) bit-copies any `T`, including legacy classes that `rel` refuses since `err_safecxx_rel_legacy` | core.h 1367–1375, 1453–1458, 2751–2759, 3046–3056, 3143–3151, 3381–3411, 4937–4943, 4982–4994 | `audit/legacy-relocation.fail.cpp` |
| B6 | `to_string(__int128)` (gnu++ modes) writes into a 24-byte buffer, ignores `value_too_large`, and returns 24 indeterminate bytes as an unchecked UTF-8 string | core.h 1905–1915 | `audit/to-string-int128-run.cpp` |
| B7 | Lock guards declare no copy constructor and have a user destructor, so `cpy` copies them: `ref_cell::ref_mut`, `mutex::lock_guard`, `shared_mutex::lock_guard` and `shared_lock_guard` give two exclusive guards (aliased `T^`) and a double unlock | core.h 2517–2546; sync.h 508–554, 604–670 | `audit/guard-copies.fail.cpp` |
| B8 | `ref_cell`'s shared count is an `int` incremented without a check; `forget(cpy r)` in a loop overflows it, after which `borrow_mut` succeeds beside a live `ref` | core.h 2482, 2493–2510, 2572–2578 | `audit/ref-cell-count-overflow-run.cpp` |
| B9 | `into_iterator` owns the buffer, declares no copy constructor and has a user destructor: `cpy it` gives two owners, so every element is dropped twice and the buffer freed twice | core.h 2698–2733 | `audit/iterator-copies.fail.cpp` |
| S1 | `atomic<T>` is `sync(true)` for any `T` and `load`/`exchange` copy `T` out; if `std::atomic<int^>` instantiates, it has B4's defect | sync.h 56–148 | none; probe by hand |

Each test states the correct behaviour. `audit/arc-get-mut-run.cpp` and
`audit/self-push-run.cpp` cover OK sites.

## Fixes

Applied 2026-12-20. Three of them are rules of the compiler, so they hold
for every library, not only std2.

- **B1.** Compiler: calling a literal operator whose first parameter is a
  pointer by name, rather than through a literal, is an unsafe operation in
  a safe context (`UnsafeOpKind::LiteralOperatorByName`, SemaSafeCxx.cpp).
  The literal syntax always passes the literal's own array, so a `safe`
  literal operator may trust its pointer, and `operator""sv2` and
  `operator""s2` stay `safe`. Test: `safe-context/literal-operator-by-name.cpp`.
  std2: `source_location::current()` takes a first parameter of a private
  key type, defaulted; access in a default argument is checked where the
  function is declared, so only the default can supply it, and the pointers
  come from `__builtin_FILE()` and `__builtin_FUNCTION()`. A location given
  by name goes to a second, `consteval`, overload, which reads each name to
  its terminator at compile time: a pointer that is not a constant, is null
  or points to unterminated text does not compile. The upstream
  `source_location_test.cxx`, which passes a local array with no terminator,
  is now expected to fail to compile (`test/upstream/lit.cfg.py`).
- **B2.** Compiler: a phantom mutable borrow (`T^/a __phantom_data`) deletes
  the implicit copy and move, as a member of mutable borrow type does
  (`visitPhantomField` in SemaDeclCXX.cpp, and the class flags in
  DeclCXX.cpp). Every class that uses the idiom is covered. Test:
  `lifetime/phantom-borrow-copy.cpp`. std2: `slice_iterator`'s `make_iter`
  members can no longer copy an iterator over mutable elements.
  `iter(self^)` takes the elements not yet yielded (`take_rest()`) and
  leaves the iterator at the end. `iter(const self^)` is a `static_assert`,
  because a copy would alias the elements the original yields later.
  Iterators over const elements copy as before.
- **B3.** `allocate_array` takes an alignment; above
  `__STDCPP_DEFAULT_NEW_ALIGNMENT__` it uses the aligned `operator new`, and
  `free_array` uses the matching `operator delete`. This applies in `vector`,
  `into_iterator`, `deque`, `shrink_to_fit` and `box::into_inner`.
- **B4.** `cell`'s constructor requires `is_clone_v<T>`.
- **B5.** Compiler: `__rel_read` and `__rel_write` refuse what `rel` refuses:
  a pinned type, and a class defined without the safety feature that is not
  trivially copyable (SemaChecking.cpp). Test: `rel/rel-builtins-pinned.cpp`.
  std2's paths that relocate with `memcpy` (`vector::relocate_array`,
  `deque::grow`) assert `relocates_as_bytes_v<T>`, which asks the same
  question in an unevaluated operand. The builtins also refuse a type whose
  relocation runs a user-defined relocation constructor, its own or a
  base's or member's (`Sema::hasSafeCxxUserRelocation`): copying its bytes
  would skip the constructor, and a constructor that re-aims a pointer into
  the object keeps an invariant its safe code may rely on. Tests:
  `rel/rel-builtins-user.cpp`, `std2/audit/user-relocation.fail.cpp`.
- **B6.** The buffer is `digits10 + 3` characters, and a failure panics.
- **B7.** `X(X const^) = delete;` in the four guards; `ref` keeps its
  counting copy.
- **B8.** `ref` panics ("ref_cell shared borrow count overflowed") before the
  count would pass `INT_MAX`.
- **B9.** `into_iterator(into_iterator const^) = delete;`.
- **S1.** `atomic<T>` requires `is_clone_v<T>`, and is `send` and `sync` only
  when `T` is `send`: it hands copies of `T` to whichever thread loads it.

## Found later

- **B10** (2026-12-21, found while writing the std2 spec's cells clause).
  Memory error in safe code: `cell<T>` was covariant in the lifetimes of
  `T`, while Rust's `Cell<T>` is invariant. A safe function taking
  `const cell<const int^/a>^` and `const int^/a` could store its second
  argument in the cell; the caller passed a cell of a longer borrow and a
  borrow of a block-scoped `y`, and read the cell after the block: ASan
  stack-use-after-scope. `unsafe_cell` holds its value in a `mutable`
  member, and the variance rule did not treat a `mutable` member as
  writable through a shared borrow. Fix (compiler): every lifetime in a
  `mutable` member is invariant (`ASTContext::getClassLifetimeVariance`),
  which makes `unsafe_cell`, `cell`, `ref_cell` and any user class with a
  `mutable` member invariant. Test: `audit/cell-variance.fail.cpp`.

Not defects, but stated for the record:
- `box::get`, `box::leak`, `string::data`, `vector::data` and
  `initializer_list::data` are safe and return raw pointers. That is sound
  only because safe code cannot dereference them, and B1 is exactly where that
  stops holding.
- `rc` is neither `send` nor `sync`; a raw-pointer member makes it non-sync by
  derivation.

## Sites

The tests already covering each site are named in short form: `u/` is
`test/std2/unit/`, `r/` is `test/std2/rust/`, `f/` is `test/fuzz/`.

### core.h

**1. source_location and the panic functions** (117–157, 212–230, 677–694, 746–763)
- Operation: `char const* unsafe` members; `fprintf("%s")` of `file_name()`
  and `function_name()`.
- Invariant: both pointers are null-terminated strings with static storage.
- Established by the defaulted builtins `__builtin_FILE()` and
  `__builtin_FUNCTION()`.
- Broken: `current` is `safe` and public, and takes any pointer.
- Verdict: **BUG (B1)**. Program:
  `std2::string s("x"); const char* p = s.data(); auto loc = std2::source_location::current(p, p, 1, 1); drp s; std2::panic("boom", loc);`
  This reads freed memory with `%s`.
- Coverage: `u/source_location.pass.cpp`, `u/panic.panic.cpp`.

**2. verify_utf by code-unit reinterpretation** (323–400)
- Operation: `reinterpret_cast` of a `char8_t`, `wchar_t` or `char16_t` slice
  to a same-sized unit type, then `slice_from_raw_parts`.
- Invariant: same size and alignment, and the same length.
- Verdict: OK.
- Coverage: `u/string_view*.cpp`, `u/string-utf8-illformed.pass.cpp`.

**3. string_view `==`** (440–448)
- Operation: `memcmp` of `size * sizeof(unit)` bytes.
- Invariant: both views hold `size` units; sizes are equal; the empty case
  returns before `memcmp`, because the view of an empty `string` has a null
  `data()`.
- Verdict: OK.

**4. Views built without a UTF check** (493–497, 543–555, 1192–1198, 1307, 1641–1644, 1863–1867)
- Operation: `basic_string_view(slice, no_utf_check)`; the constructor is not
  `safe`.
- Invariant: the slice is inside an already valid text and cut at character
  boundaries.
- `substr` panics unless both ends are `is_char_boundary`. The `trim` forms
  and `lines` cut only next to ASCII units (space, `\n`, `\r`), which no
  longer character contains. `push` encodes a checked scalar value.
- Even a broken UTF invariant cannot cause an out-of-bounds read:
  `basic_string_chars::next` reads every unit through the bounds-checked
  slice.
- Verdict: OK.
- Coverage: `u/string_view-search.pass.cpp`, `u/string_view-iter.pass.cpp`,
  `u/string-modify.pass.cpp`.

**5. Literal operators `sv2` and `s2`** (637–663, 2007–2033)
- Operation: `slice_from_raw_parts(p, len)` of the argument.
- Invariant: `p` points to `len` units of a string literal (static storage).
- Broken: an explicit call
  `std2::literals::string_literals::operator""sv2(p, n)` from safe code takes
  any `p` and `n`, and returns a `string_view/static` over them.
- Verdict: **BUG (B1)**.
- Coverage: none for explicit calls.

**6. allocate_array, allocated_or_panic, c_text** (707–742)
- Operation: `__builtin_mul_overflow`, then `::operator new(bytes, nothrow)`.
- Invariant: the result holds `n * size` bytes, or the call panics.
- The byte count and the overflow check hold.
- The result is aligned only to `__STDCPP_DEFAULT_NEW_ALIGNMENT__`.
- `c_text` is not `safe`, and is used only inside unsafe blocks.
- Verdict: **BUG (B3)** for over-aligned element types; OK otherwise.
- Coverage: `capacity-overflow-run.cpp`, `alloc-failure-run.cpp`.

**7. subslice** (768–774)
- Operation: pointer offset.
- Invariant: `begin <= end <= length`, checked first.
- Verdict: OK.
- Coverage: `subslice-run.cpp`.

**8. slice_iterator** (1077–1114)
- Operation: `T* unsafe p_`; dereference and increment in `next`.
- Invariant: `p_ <= end_`, inside one slice that lives for `a`.
- Each element is yielded once: this is what makes a yielded `T^` unique.
- Broken: the class has only raw pointers and a `T^/a __phantom_data`
  member. The rule that deletes the copy of a class holding a mutable borrow
  skips phantom members (`SpecialMemberVisitor::visit`), so for a mutable `T`
  the class is trivially copyable. `slice_iterator<int> b = a;` then yields
  the same `int^` twice.
- Rust's `IterMut` is not `Clone`.
- Verdict: **BUG (B2)**. The shared form (`const T`) copies by design:
  `u/vector-iter.pass.cpp`.

**9. manually_drop::destroy and forget** (1316–1343)
- `destroy` is not `safe`; `forget` only leaks.
- Verdict: OK.

**10. unsafe_cell** (1345–1365)
- Operation: `addr` of a `mutable T`.
- `get` returns a raw pointer.
- `sync(false)`.
- Verdict: OK.

**11. replace, swap, exchange, swap_elements** (1367–1375, 3381–3411, 3709–3712)
- Operation: `__rel_read` and `__rel_write` through borrows.
- Invariant: the borrows are distinct live objects, which the checker
  guarantees, and `T` may be relocated as bytes.
- The second half is not checked: `std2::swap(^a, ^b)` on two objects of a
  legacy class that points into itself (an SSO `std::string`) leaves each
  pointing into the other, and `swap` is `safe`.
- Verdict: **BUG (B5)** for legacy `T`; OK for everything else.
- Coverage: `u/utility.pass.cpp`.

**12. box** (1380–1459)
- Operation: `T* unsafe p_`; `delete p_`; `__rel_read` plus
  `::operator delete` in `into_inner`.
- Invariant: `p_` is a non-null single-object allocation of `new T`. It is
  established by `box(T)` (which panics on null) and `make_default` (throwing
  `new`); `box(T*)` is not `safe`.
- `niche_zero` relies on a non-null pointer, and it holds.
- `into_inner` frees with unsized, unaligned `::operator delete`, a mismatch
  for an over-aligned `T` allocated by aligned `new`.
- Copy: `box(const box&) = delete` plus the constrained borrow copy
  (`u/box.fail.cpp`, `clone-borrows.cpp`).
- Verdict: **BUG (B3, into_inner)**; OK otherwise.
- Coverage: `u/box.*`, `r/boxed.pass.cpp`.

**13. cell** (1470–1498)
- Operation: `cpy` and assignment through `unsafe_cell::get`.
- Invariant: `T` is trivially copyable and trivially destructible, so a
  bitwise copy is a full copy and nothing is owned.
- Broken: a mutable borrow type passes both tests.
  ```
  std2::vector<int> v{1};
  std2::cell<std2::vector<int>^> c(^v);
  auto a = c.get();
  auto b = c.get();
  const int^ e = (*a)[0];
  for (int i = 0; i < 100; ++i) mut b.push_back(i);
  return *e;  // reads freed memory
  ```
  The checker sees `a` and `b` as unrelated copies.
- Verdict: **BUG (B4)**. `sync(false)` is right.
- Coverage: `u/cell.pass.cpp`, `r/cell.*`.

**14. initializer_list** (1503–1563)
- Operation: `T* unsafe _cur`; `__rel_read` in `next`; destroys
  `[_cur, _end)`.
- Invariant: `[_cur, _end)` are live elements the list owns.
- The constructor from a slice is private (compiler-provided).
- `advance` is not `safe`.
- Copy and assignment are deleted.
- Verdict: OK.
- Coverage: `u/initializer_list.pass.cpp`.

**15. basic_string storage** (1593–1892)
- Operation: `value_type* unsafe p_`; `memcpy`, `memmove`, `::operator new`
  and `delete`.
- Invariant: `p_` is null with capacity 0, or holds `capacity_` units of
  which `size_` are valid.
- `reserve` copies `size` units into a buffer of at least `n`. `grow_for` at
  least doubles. `append` and `insert` call it first. `insert` and `erase`
  check boundaries and `pos <= size`.
- Empty cases return before any `memcpy` with a null pointer.
- Appending a view of the string itself is rejected by the checker (`self^`
  against a shared borrow).
- `to_upper` and `to_lower` index below `size_`.
- Verdict: OK.
- Coverage: `u/string*.cpp`, `string-ops-*.cpp`, `f/string.cpp`.

**16. to_string for integers** (1905–1915)
- Operation: `std::to_chars` into `char buf[24]`; the result is wrapped
  without a UTF check.
- Invariant: every value of `T` fits in 24 characters. That is true for every
  standard integer type, but not for `__int128` or `unsigned __int128`, which
  are `is_integral` in gnu++ modes (39 digits).
- `r.ec` is ignored, so the result is 24 indeterminate bytes, which may not
  be UTF-8.
- Verdict: **BUG (B6)**. Correctness, not memory: the bytes stay inside
  `buf`.
- Coverage: `u/to_string*.cpp` (standard types only).

**17. to_string for floating point and bool, and parse** (1919–1999)
- Floating point:
  - The buffer is sized from `numeric_limits`.
  - It panics on `r.ec`.
- `parse`:
  - It reads `*first` only after the emptiness check.
  - Its pointers stay within `[data, data + size)`.
  - `c_text` copies the text with a terminating null for `strtod`.
- Verdict: OK.
- Coverage: `u/to_string-huge.pass.cpp`, `u/parse.pass.cpp`,
  `r/num-parse.pass.cpp`.

**18. chrono** (2071–2175)
- Overflow builtins with a panic, and `clock_gettime`.
- Verdict: OK.
- Coverage: `u/chrono.*`.

**19. io** (2186–2342)
- `fwrite` of `sv.data()` and `sv.size()`; `printf` of scalars with matching
  conversions; `fixed_text` clamps `snprintf`'s return value to the buffer.
- Verdict: OK.
- Coverage: `u/io.pass.cpp`.

**20. rc and rc::weak** (2347–2472)
- Operation: `rc_inner* unsafe p_`; non-atomic counts; `delete p_`;
  `const_cast` in `get_mut`.
- Invariant: `strong_` is the number of `rc`s. `weak_` is the number of
  `weak`s plus 1 while `strong_ > 0`. The value is live while `strong_ > 0`,
  and the allocation while `weak_ > 0`.
- Copies go through the declared borrow constructors. `cpy` chooses them,
  which `u/rc.pass.cpp` checks by count.
- The value is destroyed after `strong_` reaches 0. A weak upgrade during
  that destruction sees 0 and gives none. The weak share is released last, so
  a destructor that drops weaks cannot free the block under the running `rc`.
- `get_mut` requires 1 and 1.
- Neither `send` nor `sync` (raw-pointer member).
- `size_t` counts would need 2^64 `forget`s to overflow.
- Verdict: OK.
- Coverage: `u/rc.pass.cpp`, `r/rc.pass.cpp`, `expected-atomic-io-rc-run.cpp`.

**21. ref_cell** (2478–2591)
- Operation: `T*` in the guards, dereferenced in `unsafe`; the count is in a
  `cell<int>`.
- Invariant: count > 0 means that many `ref`s; -1 means one `ref_mut`;
  0 means free.
- `ref`'s declared borrow copy increments the count. OK.
- **B7**: `ref_mut` has no declared copy. `auto m2 = cpy m;` gives two
  `ref_mut` (two `T^`), and the count ends at +1.
- **B8**: `int` overflow after 2^31 `forget(cpy r)`. That is signed overflow,
  and then a negative count lets `try_borrow_mut` succeed beside a live `ref`.
- `get_mut(self^)` is exclusive by borrow. OK.
- Verdict: **BUG (B7, B8)**.
- Coverage: `u/cell.pass.cpp`, `u/ref_cell.fail.cpp`, `u/ref_cell.panic.cpp`.

**22. into_iterator** (2698–2733)
- Operation: `origin_` and `p_`; `__rel_read` of the elements in
  `[p_, end_)`; frees `origin_`.
- Invariant: it alone owns the buffer and `[p_, end_)`.
- Its constructor is not `safe`, but `make_iter::iter(self)` hands one out,
  and it has no declared copy.
- Verdict: **BUG (B9)**. Program:
  `auto it = impl<std2::vector<std2::string>, std2::make_iter>::iter(rel v); auto it2 = cpy it;`
  This gives a double free when both are dropped.
- Coverage: `u/vector-iter.pass.cpp` (consuming for, early exit).

**23. vector** (2737–3163)
- Operation: `T* unsafe p_`; `__rel_read`, `__rel_write`, `memcpy` and
  `memmove` of elements; `::operator delete`.
- Invariant: `p_` holds `capacity_` slots, of which `[0, size_)` are live.
  Every path keeps it:
  - Growth relocates `size_` elements into a buffer of `n >= size_` slots.
  - `clear`, `truncate`, `erase`, `retain` and `dedup` lower `size_` before
    any element destructor or user callback runs, so a reentrant destructor
    sees no element twice (at worst some leak).
  - `insert_range` copies the new elements into a separate vector before
    shifting.
  - `insert` and `push_back` grow before writing.
  - `swap`, `swap_remove` and `remove` check bounds first.
- Self-aliasing (`v.push_back(v[0])`) is rejected by the checker: `self^`
  against a shared borrow of `v`. A copy made first (`cpy v[0]`) is a
  separate value.
- Panics abort, so no partly-updated state is observable.
- Unwinding is possible only through user `unsafe` code that throws from a
  callback:
  - `retain` leaks the rest.
  - The other paths have no gap while user code runs.
- `operator[](…, no_runtime_check)` is not `safe`.
- Verdict: OK, apart from **B3** (alignment) and **B5** (legacy `T` reaches
  the storage through `insert`, whose `rel t` is inside an unsafe block, or
  through an initializer list).
- Coverage: `u/vector*.cpp`, `vector-ops-run.cpp`, `asan-run.cpp`,
  `f/vector.cpp`.

**24. file and read_line** (3203–3332)
- Operation: `FILE* unsafe f_`; `fread` and `fwrite` with slice lengths;
  `c_text` for `fopen`.
- Invariant: `f_` is an open stream owned by this object. The constructor is
  private, the copy is deleted (`u/file.fail.cpp`), and paths with a zero
  byte are refused.
- Verdict: OK.
- Coverage: `u/file*.cpp`, `file-run.cpp`.

**25. reverse, sort, stable_sort, rotate and partition** (3443–3697)
- Operation: `swap_elements` on the slice's pointer; heap sort; order arrays.
- Invariant: whole elements are exchanged only between calls of the user's
  comparator or predicate, so each call sees every element exactly once.
  Indices are below `n`.
- Verdict: OK (B5 applies to a legacy `T`).
- Coverage: `u/algorithm*.cpp`, `algorithm-run.cpp`.

**26. copy** (3485–3496)
- `memcpy` only for trivially copyable `T`.
- Equal lengths are checked.
- The checker keeps `dst` (mutable) from overlapping `src`.
- `is_clone_v` excludes mutable borrows.
- Verdict: OK.

**27. numeric** (3751–3852)
- Overflow builtins.
- Verdict: OK.
- Coverage: `u/numeric.pass.cpp`, `f/numeric.cpp`.

**28. priority_queue** (4058–4089)
- `swap_elements` on `items_`, with indices `< size`, never while `less_`
  runs.
- Verdict: OK.
- Coverage: `u/priority_queue.pass.cpp`, `f/heap.cpp`.

**29. deque** (4843–5000)
- Operation: ring buffer `p_`, `capacity_`, `head_`, `size_`.
- Invariant: the slots `slot(0..size_)` are live, and
  `slot(i) = (head_ + i) mod capacity_`; `slot` is reached only when
  `capacity_ > 0`.
- Growth copies the elements in ring order. `clear` and the pops lower
  `size_` before dropping.
- Verdict: OK, apart from **B3**.
- Coverage: `u/deque*.cpp`, `f/deque.cpp`, `split-condvar-set-deque-run.cpp`.

`map`, `set`, `unordered_map`, `unordered_set`, `stack`, `queue`, `pair`,
`tuple`, the views and the interfaces contain no unsafe code: they are built
on `vector` and `deque` with checked indexing.

### sync.h

**30. atomic** (56–148)
- Operation: `unsafe_cell<std::atomic<T> unsafe>`; every operation goes
  through `get()`.
- The copy is deleted; relocation is allowed (the owner is the only user).
- `sync(true)` is right for the scalar types `std::atomic` takes.
- Verdict: **SUSPECT (S1)** for a mutable borrow `T` (see B4).
- Coverage: `u/atomic.pass.cpp`, `r/atomic.pass.cpp`.

**31. atomic_flag** (150–176)
- Verdict: OK.

**32. arc and arc::weak** (181–342)
- Operation: atomic counts (seq_cst); `delete p_`; `const_cast` in
  `get_mut`.
- Invariant: as `rc`.
- `upgrade` increments only from a non-zero count (CAS loop).
- `get_mut` holds `weak_` at `weak_locked` while it reads `strong_`.
- `downgrade` waits for that. A weak copy or drop cannot meet `weak_locked`,
  because `get_mut` takes it only when `weak_ == 1`, that is, when no weak
  exists.
- `send` and `sync` require `T` to be both.
- Verdict: OK.
- Coverage: `u/arc*.cpp`, `tsan-run.cpp`, `r/alloc_sync.pass.cpp`.
  `get_mut` had no test: `audit/arc-get-mut-run.cpp`.

**33. this_thread** (344–358)
- Verdict: OK.

**34. Held-lock registry** (363–411)
- A thread-local list of locks.
- The guards are `send(false)`, so a lock is released on the thread that
  recorded it.
- Verdict: OK.
- Coverage: `relock-run.cpp`.

**35. condition_variable** (423–488)
- Boxed state with a stable address.
- `wait_locked` is not `safe`. It is reached only through
  `lock_guard::wait(self^)`, which keeps the data's borrows from crossing the
  wait.
- A second mutex panics.
- Verdict: OK.
- Coverage: `u/condition_variable*.cpp`, `r/condvar.pass.cpp`.

**36. mutex** (494–586)
- Operation: the data is in `unsafe_cell`; the guard holds `mutex const^`; it
  unlocks in its destructor.
- Invariant: one `lock_guard` per lock, held by the locking thread.
- `send(T~is_send)` and `sync(T~is_send)` are right. The guard is
  `send(false)`.
- Broken: `auto g2 = cpy g;` (implicit copy) gives two guards, so two `T^`,
  and a double unlock.
- Verdict: **BUG (B7)**.
- Coverage: `u/mutex.*`, `r/mutex.pass.cpp`, `relock-run.cpp`.

**37. shared_mutex** (591–723)
- `sync` requires `T` to be both `send` and `sync`, which is right.
- Both guards have B7's defect. A copied `shared_lock_guard` unlocks the
  shared mode twice.
- Verdict: **BUG (B7)**.
- Coverage: `u/shared_mutex.pass.cpp`, `r/rwlock.pass.cpp`.

**38. once_flag and call_once** (730–782)
- `run` is not `safe`. It runs `f` under a lock with the lock recorded, so a
  reentrant `call_once` panics. `done` is published with release and acquire.
- Verdict: OK.
- Coverage: `u/once.pass.cpp`, `r/once.pass.cpp`.

**39. latch** (786–845)
- The count is under a lock; `count_down` panics after the lock is released.
- Verdict: OK.

**40. thread** (850–900)
- `call` is private and takes ownership of the leaked box.
- The constructor requires `F` and `Args` to be `send` and to have static
  lifetimes. If `std::thread` throws, the box is still owned and is dropped.
- The destructor detaches.
- Verdict: OK.
- Coverage: `u/thread*.cpp`.

### format.h and interop.h

**41. format_string and format** (format.h 65–110)
- Operation: `const char* unsafe text_` from a `consteval` constructor.
- Invariant: the constructor runs at compile time on an array that has
  static storage, and `std::format_string` checks the text against the
  argument types, so `vformat` cannot read past the arguments.
- The output is UTF-checked when it is wrapped.
- Verdict: OK.
- Coverage: `u/format.*`.

**42. println(const std::string^)** (interop.h 48–50)
- `c_str()` of a live `std::string`.
- Verdict: OK.
