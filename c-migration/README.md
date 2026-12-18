# C migration fixture

Two C programs, an easy one and a hard one, taken through the stages of the
plan for C code (the "C codebases" sections of `ROADMAP.md` and `TASKS.md`), with a test for what
each stage must produce. The migration tools don't exist yet: stages 1 and 2
were done by hand, and these tests are what a tool has to reproduce.

The easy program, `Inputs/intbuf.c`, is a growable buffer of ints written
the way C usually is, so that it contains each kind of pointer the plan has
to classify.

## Stages and tests

| Stage | File | Test | What the test establishes |
|---|---|---|---|
| 0. The C program | `Inputs/intbuf.c` | `stage0-c.cpp` | It builds and runs as C. `-Wc++-compat` names every construct stage 1 must fix (10 warnings, 3 kinds). Compiled as C++ unchanged, it fails at those places |
| | | `stage0-bugs.cpp` | Its two latent bugs are real: under AddressSanitizer, a pointer kept across a push is a use after free, and a sum past the length is a buffer overflow |
| 1. Valid C++ | `Inputs/intbuf-stage1.cpp` | `stage1-cxx.cpp` | After only mechanical fixes it compiles as C++ and still as C, prints the same, has no compatibility warnings left, and differs from stage 0 in exactly the 9 lines the warnings named |
| 2. Safe C++ | `Inputs/intbuf-safe.h` | `stage2-safe.cpp` | Every function is `safe`, with no `unsafe` block in the ported code. Same output. The overflow panics |
| | | `stage2-borrow.cpp` | The use after free does not compile |

## Stage 1: the mechanical fixes

| Kind | In this program | Fix |
|---|---|---|
| A C++ keyword used as a name | a variable called `new` | rename |
| `void*` converted without a cast | results of `malloc` and `realloc`; the callback's `void *ctx` | add the cast |
| `int` converted to an enumeration | `enum order o = 1` | add the cast |

## Stage 2: what each pointer became

| In C | What it meant | In Safe C++ |
|---|---|---|
| `int *data` with `len` and `cap` in a struct | an owner of a growable array | `std2::vector<int>` |
| `struct intbuf *` from `intbuf_new`, given to `intbuf_free` | an owner of one object | a value, dropped at the end of its scope |
| `struct intbuf *b` in `intbuf_push`, `intbuf_sort` | changed, not kept | `intbuf^` (mutable borrow) |
| `const struct intbuf *b` in `intbuf_range`, `intbuf_each` | read, not kept | `const intbuf^` (shared borrow) |
| `const int *p, size_t n` in `sum` | a pointer with a count | `const [int; dyn]^` (slice) |
| `int *` returned by `intbuf_max`, `NULL` if empty, "valid until the next push" | a nullable pointer into the argument | `std2::optional<int^>`, whose lifetime is the comment's rule |
| `int *lo, int *hi` in `intbuf_range` | out-parameters | `int^` |
| `void (*fn)(int, void *), void *ctx` | a callback with an untyped context | a template: `F fn, C^ ctx` |
| `const void *` in the `qsort` comparisons | untyped elements | gone: `std2::sort` with a typed comparison |

What changed besides the pointers: `intbuf_push` no longer returns an error
code, because running out of memory panics; and `enum order` became
`enum class`.

## Hard fixture

The easy fixture has only pointers that classify cleanly. `Inputs/symtab.c`
is the opposite: a symbol table for a tiny configuration language, written
with fifteen C idioms that have no one-line translation to safe code. Each is
numbered in the source, and the same numbers mark what became of it in
`Inputs/symtab-safe.h`. The program has seven bug modes, one for each mistake
the idioms invite.

Stage 2 here is a redesign, not a translation: the data structures change.
What the tests hold fixed is the output, which is the same, byte for byte, in
C, in C++ and in Safe C++.

| Stage | File | Test | What the test establishes |
|---|---|---|---|
| 0. The C program | `Inputs/symtab.c` | `hard-stage0-c.cpp` | It builds and runs as C. `-Wc++-compat` gives 10 warnings of 2 kinds: 9 conversions from `void*` and 1 tentative definition. Compiled as C++ unchanged, it fails with 11 errors at those places |
| | | `hard-stage0-bugs.cpp` | The program is clean under ASan and UBSan, and six of the seven bug modes are reported by them. The seventh, a name kept from the arena across a reset, is not detected: it prints the wrong text |
| 1. Valid C++ | `Inputs/symtab-stage1.cpp` | `hard-stage1-cxx.cpp` | After only mechanical fixes it compiles as C++ and still as C, prints what the original prints, has no compatibility warnings left, and differs from stage 0 in exactly 11 lines. Three C constructs remain as Clang extensions (flexible array member, array designators, variable-length array) |
| 2. Safe C++ | `Inputs/symtab-safe.h` | `hard-stage2-safe.cpp` | Every function is `safe`; the one `unsafe` block is the type pun. Same output. An id kept after its symbol is removed finds nothing |
| | | `hard-stage2-borrow.cpp` | Removing while iterating, a name kept while its text changes, a symbol borrowed across its removal, and a callback context that goes away before the table: none compiles. Each has an accepted version beside it |
| | | `hard-stage2-ownership.cpp` | A reference given away twice, or read after it is given away, does not compile |
| | | `hard-stage2-types.cpp` | Reading a union member without a match, a match that leaves a tag out, and a type pun outside `unsafe` do not compile |
| | | `hard-stage2-double-drop.cpp` | Expected failure: two `drp` statements on one object should not compile, and do (see below) |

### The fifteen idioms

| # | C idiom | Stage 1 | In Safe C++ | Bug mode, and the test that shows it gone |
|---|---|---|---|---|
| 1 | Intrusive doubly linked list with `container_of` | unchanged | `std2::map` from an id to the symbol; ids are handed out in order, so iteration is in order of definition | `iterate-delete`: `hard-stage2-borrow.cpp` |
| 2 | Bump arena; every allocation dies at the reset | unchanged | gone: a name is a `string_view` of the input, whose lifetime the compiler tracks | `stale-arena` (undetected in C): `hard-stage2-borrow.cpp` |
| 3 | Tagged union | unchanged | `choice value`, read only through `match` | `wrong-member`: `hard-stage2-types.cpp` |
| 4 | Hand-kept reference count and an "owned" flag in bit-fields | cast on `calloc` | `std2::rc<value>`; the flag is gone, because a `string` always owns its text | `double-unref`: `hard-stage2-ownership.cpp`, `hard-stage2-double-drop.cpp`. `not-owned` can't be written |
| 5 | Flexible array member; a node that points at another node | cast on `malloc` | `std2::string` for the name; the other node's id, an `optional<size_t>` | `use-after-undefine`: `hard-stage2-borrow.cpp`, and the STALE run of `hard-stage2-safe.cpp` |
| 6 | Global mutable state and an errno-style last error | unchanged | one `table` object passed to the functions; errors are returned as `std2::expected` | `hard-stage2-safe.cpp` (same output) |
| 7 | Stored callback with a `void*` context | unchanged | a `safe` function pointer and a typed shared borrow of a `cell`, whose lifetime the table carries | `hard-stage2-borrow.cpp` (context dropped, context escapes) |
| 8 | Variadic constructor with a count | cast on `calloc` | a function taking a `vector`, whose length is the count | `short-list` can't be written |
| 9 | Table of function pointers indexed by the tag, with designated initializers | forward declaration made `extern`, definition no longer `static` | one function per operation, each an exhaustive `match` | `hard-stage2-types.cpp` (incomplete match) |
| 10 | Type punning through a union | unchanged | `memcpy` in the program's one `unsafe` block | `hard-stage2-types.cpp` (the same call outside `unsafe`) |
| 11 | `goto` cleanup | unchanged | gone: whatever a function owns is dropped on every path out | `hard-stage2-safe.cpp` (the bad-name path) |
| 12 | Out-parameter that hands a `malloc`'d copy to the caller | cast on `malloc` | the copy is the return value, `expected<string, error>` | `hard-stage2-safe.cpp` |
| 13 | Parsing with a cursor and an end pointer | casts on `memchr`, `malloc`, `realloc` | a `string_view` and a position; every read is bounds-checked | `hard-stage2-safe.cpp` |
| 14 | Variable-length array of pointers, sorted with `qsort` | unchanged | a `vector` of (name, id) pairs and `std2::sort` | `hard-stage2-safe.cpp` |
| 15 | In-place edit with overlapping `memmove` | unchanged | `string::erase` | `hard-stage2-safe.cpp` |

### What the hard fixture found

- **Stage 1 is small even here.** Eleven changed lines for 533 lines of
  idiomatic C, all of two kinds. The `memchr` results need a cast in C++
  only because its C++ overload returns `const void*`. Nothing about the
  idioms themselves blocks compiling as C++; three survive as extensions.
- **Stage 2 is where all the work is**, and none of it is mechanical: nine of
  the fifteen idioms were replaced by a different data structure, not by a
  safe spelling of the same one.
- **One bug class moved to run time instead of disappearing.** A symbol's id
  can still outlive the symbol. That is a lookup that finds nothing, not a
  read of freed memory, but the program must still handle it.
- **It found a compiler defect, since fixed.** `drp v; drp v;` was accepted
  and ran the destructor twice; for an `rc` that is a use after free in safe
  code. A second `drp` is now rejected like any other use of a dropped
  object, and `hard-stage2-double-drop.cpp` checks it.
- **The sanitizers missed one of the seven C bugs** (the stale arena name).
  The borrow checker rejects its counterpart.

## What these fixtures do not cover

Both are single files. Not here: a library with a public C header that other
C code keeps calling (stage 2 changes every signature), C that is called
from assembly or relies on a fixed layout, threads and signal handlers,
`setjmp`/`longjmp`, macros that generate declarations, and a struct that
points into itself. The plan's remaining risk is in the first of these.
