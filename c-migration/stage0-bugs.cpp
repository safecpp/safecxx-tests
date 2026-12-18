// C migration fixture: the two bugs the C program invites are real. Built as
// C with AddressSanitizer, keeping a pointer across a push reads freed
// memory, and summing past the length reads outside the allocation. C
// accepts both; stage 2 has to make each impossible.
// REQUIRES: safecxx, asan
// RUN: %safecxx -x c -std=c17 -g -fsanitize=address %S/Inputs/intbuf.c -o %t
// RUN: not %t dangling 2>&1 | FileCheck %s --check-prefix=DANGLING
// RUN: not %t overflow 2>&1 | FileCheck %s --check-prefix=OVERFLOW

// DANGLING: ERROR: AddressSanitizer: heap-use-after-free
// OVERFLOW: ERROR: AddressSanitizer: heap-buffer-overflow
