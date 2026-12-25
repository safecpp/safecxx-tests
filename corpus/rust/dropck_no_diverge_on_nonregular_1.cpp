// A non-regular recursive type (each level nests the element type one level
// deeper) is rejected rather than sending the checker into an infinite
// loop.
//
// Rust's enum becomes a choice template; PhantomData<&'static T> becomes a
// static borrow. rustc stops in drop-check with an overflow error; this
// compiler stops earlier, instantiating the type, at the template depth
// limit.
//
// Translated from rust-lang/rust tests/ui/dropck/dropck_no_diverge_on_nonregular_1.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-choice, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
struct Digit {
  T elem;
};

template<class T>
struct Node { const T^/static m; };

template<class T>
choice FingerTree {
  Single(T),
  // Bug report said Digit after Box would stack overflow (versus
  // Digit before Box; see dropck_no_diverge_on_nonregular_2).
  Deep(std2::box<FingerTree<Node<T>>>, Digit<T>) // expected-note 0+ {{in instantiation of template class}} \
        // expected-note 0+ {{during template argument deduction for class template partial specialization}} \
        // expected-note 0+ {{while checking constraint satisfaction}} \
        // expected-note {{skipping}}
};

int main() safe {
  FingerTree<int> ft =
    FingerTree<int>::Single(1); // expected-note {{in instantiation of template class 'FingerTree<int>' requested here}}
}

// expected-note@*:* 0+ {{in instantiation of template class}}
// The limit is reached where FingerTree names box, or within box.
// expected-error@*:* {{recursive template instantiation exceeded maximum depth of 1024}}
// expected-note@*:* {{use -ftemplate-depth=N to increase recursive template instantiation depth}}
