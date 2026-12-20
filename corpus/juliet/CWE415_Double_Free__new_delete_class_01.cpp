// Double free: a heap class object is destroyed twice.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE415_Double_Free/s02/CWE415_Double_Free__new_delete_class_01.cpp
// (see third_party/corpus/README.md). new/delete becomes std2::box and drp;
// the uninitialized new becomes box::make_default(). TwoIntsClass is
// redefined as in std_testcase.h. The Juliet bad() must be rejected;
// goodG2B() and goodB2G() must compile.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

class TwoIntsClass {
public:
  int intOne;
  int intTwo;
};

void bad() safe {
  std2::box<TwoIntsClass> data = std2::box<TwoIntsClass>::make_default();
  drp data; // expected-note {{'data' dropped here}}
  drp data; // expected-error {{cannot use 'data' of type 'std2::box<TwoIntsClass>' after it was dropped}}
}

// Good source, bad sink: the object is destroyed once, by the sink.
void goodG2B() safe {
  std2::box<TwoIntsClass> data = std2::box<TwoIntsClass>::make_default();
  drp data;
}

// Bad source, good sink: the source destroys the object and the sink does
// not destroy it again.
void goodB2G() safe {
  std2::box<TwoIntsClass> data = std2::box<TwoIntsClass>::make_default();
  drp data;
}
