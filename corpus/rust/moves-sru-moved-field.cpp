// Building a struct from the fields of another copies its scalar fields but
// moves its owning ones, so doing it twice is rejected once an owning field
// is taken twice.
//
// Rust's struct update syntax (..f) becomes explicit initializers for the
// remaining fields, copying the scalar and relocating the boxes.
//
// Translated from rust-lang/rust tests/ui/moves/moves-sru-moved-field.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using Noncopyable = std2::box<long>;

struct Foo {
  long copied;
  std2::box<long> moved;
  Noncopyable noncopyable;
};

void test0(Foo f, Noncopyable g, Noncopyable h) safe {
  // Only the copyable field comes from f, so nothing is moved out of it.
  Foo _b { .copied = f.copied, .moved = std2::box<long>(1), .noncopyable = rel g };
  Foo _c { .copied = f.copied, .moved = std2::box<long>(2), .noncopyable = rel h };
}

void test1(Foo f, Noncopyable g, Noncopyable h) safe {
  // The boxed field comes from f, so it is moved.
  Foo _b { .copied = f.copied, .moved = rel f.moved, .noncopyable = rel g }; // expected-note {{'f.moved' relocated here}}
  Foo _c { .copied = f.copied, .moved = rel f.moved, .noncopyable = rel h }; // expected-error {{cannot use 'f.moved' of type 'std2::box<long>' after it was relocated}}
}

int main() safe {}
