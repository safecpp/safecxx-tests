// Use after free: a heap array is destroyed and then read.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE416_Use_After_Free/CWE416_Use_After_Free__new_delete_array_char_01.cpp
// (see third_party/corpus/README.md). new[]/delete[] becomes a std2::box of
// an array ([char; 100]) and drp; the uninitialized new[] becomes
// box::make_default(), and memset becomes a loop. The Juliet bad() must be
// rejected; goodG2B() and goodB2G() must compile.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void bad() safe {
  std2::box<[char; 100]> data = std2::box<[char; 100]>::make_default();
  for (size_t i = 0; i < 100 - 1; i++) {
    (*mut data)[i] = 'A';
  }
  (*mut data)[100 - 1] = '\0';
  drp data; // expected-note {{'data' dropped here}}
  std2::println(*data); // expected-error {{cannot use 'data' of type 'std2::box<[char; 100]>' after it was dropped}}
}

// Good source, bad sink: the array is not destroyed before use.
void goodG2B() safe {
  std2::box<[char; 100]> data = std2::box<[char; 100]>::make_default();
  for (size_t i = 0; i < 100 - 1; i++) {
    (*mut data)[i] = 'A';
  }
  (*mut data)[100 - 1] = '\0';
  std2::println(*data);
}

// Bad source, good sink: the array is destroyed and not used afterwards.
void goodB2G() safe {
  std2::box<[char; 100]> data = std2::box<[char; 100]>::make_default();
  for (size_t i = 0; i < 100 - 1; i++) {
    (*mut data)[i] = 'A';
  }
  (*mut data)[100 - 1] = '\0';
  drp data;
}
