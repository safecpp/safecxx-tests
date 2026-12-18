// Hard C migration fixture: the bugs the C idioms invite are real. Each
// mode of Inputs/symtab.c runs one, built as C with AddressSanitizer and
// UndefinedBehaviorSanitizer. Six are caught at run time. The seventh, a
// name kept from the arena across a reset, is not: the arena's memory is
// still allocated, so the sanitizers see nothing and the program prints the
// text that was copied there next. C accepts all seven; stage 2 has to make
// each impossible.
// REQUIRES: safecxx, asan
// RUN: %safecxx -x c -std=c17 -g -fsanitize=address,undefined %S/Inputs/symtab.c -o %t
// RUN: %t | FileCheck %s --check-prefix=CLEAN
// RUN: not %t iterate-delete 2>&1 | FileCheck %s --check-prefix=ITERATE
// RUN: not %t wrong-member 2>&1 | FileCheck %s --check-prefix=MEMBER
// RUN: not %t double-unref 2>&1 | FileCheck %s --check-prefix=DOUBLE
// RUN: not %t not-owned 2>&1 | FileCheck %s --check-prefix=NOTOWNED
// RUN: %t stale-arena 2>&1 | FileCheck %s --check-prefix=ARENA
// RUN: not %t use-after-undefine 2>&1 | FileCheck %s --check-prefix=GONE
// RUN: not %t short-list 2>&1 | FileCheck %s --check-prefix=SHORT

// Without a bug mode the program is clean under both sanitizers.
// CLEAN: symbols 5
// CLEAN-NOT: ERROR
// CLEAN-NOT: runtime error

// [1] Removing while walking the intrusive list: the next link is read from
// a freed node.
// ITERATE: ERROR: AddressSanitizer: heap-use-after-free
// ITERATE: symtab.c:496

// [3] The tag says int and the text member is read: the integer 42 is used
// as a pointer.
// MEMBER: ERROR: AddressSanitizer: SEGV on unknown address 0x00000000002a

// [4] One reference dropped twice: the count is read from freed memory.
// DOUBLE: ERROR: AddressSanitizer: heap-use-after-free
// DOUBLE: in value_unref

// [4] Text that points at a literal, marked as owned, is passed to free.
// NOTOWNED: ERROR: AddressSanitizer: {{SEGV|attempting free}}
// NOTOWNED: in value_unref

// [2] Not detected: the stale name reads the arena's next contents.
// ARENA: kept OTHER
// ARENA-NOT: ERROR

// [5] A pointer to a symbol outlives the symbol.
// GONE: ERROR: AddressSanitizer: heap-use-after-free
// GONE: symtab.c:524

// [8] The count says three and two arguments are passed: the third item is
// whatever the calling convention left there.
// SHORT: {{runtime error|ERROR: AddressSanitizer}}
// SHORT: symtab.c:115
