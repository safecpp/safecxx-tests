// Use after free: the object is destroyed and then read.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE416_Use_After_Free/CWE416_Use_After_Free__new_delete_int64_t_01.cpp
// (see third_party/corpus/README.md). new/delete becomes std2::box and drp.
// The Juliet bad() must be rejected; goodG2B() and goodB2G() must compile.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void bad() safe {
  std2::box<int64_t> data(5LL);
  drp data; // expected-note {{'data' dropped here}}
  std2::println(*data); // expected-error {{cannot use 'data' of type 'std2::box<int64_t>' (aka 'std2::box<long>') after it was dropped}}
}

// Good source, bad sink: the object is not destroyed before use.
void goodG2B() safe {
  std2::box<int64_t> data(5LL);
  std2::println(*data);
}

// Bad source, good sink: the object is destroyed and not used afterwards.
void goodB2G() safe {
  std2::box<int64_t> data(5LL);
  drp data;
}
