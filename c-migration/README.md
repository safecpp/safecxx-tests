# C migration fixture

One small C program taken through the stages of the plan for C code (the
"C codebases" sections of `ROADMAP.md` and `TASKS.md`), with a test for what
each stage must produce. The migration tools don't exist yet: stages 1 and 2
were done by hand, and these tests are what a tool has to reproduce.

The program, `Inputs/intbuf.c`, is a growable buffer of ints written the way
C usually is, so that it contains each kind of pointer the plan has to
classify.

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

## What this fixture does not cover

It is one easy program. Idiomatic C that has no direct safe shape is not
here: intrusive linked lists, a struct that points into itself, arenas with
manual lifetimes, `goto` cleanup, unions used as variants, and pointer
arithmetic that is more than indexing. Those need fixtures of their own, and
they are where the plan's risk is.
