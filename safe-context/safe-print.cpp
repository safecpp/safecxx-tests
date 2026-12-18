// The safe-operator and a dependent safe(B) specifier print back as written.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s | FileCheck %s

#feature on safety

void s() safe;

// CHECK: template <bool B> void maybe_safe() safe(B);
template <bool B> void maybe_safe() safe(B);

// CHECK: bool b = safe(s());
bool b = safe(s());

// CHECK: static_assert(safe(maybe_safe<true>()));
static_assert(safe(maybe_safe<true>()));
