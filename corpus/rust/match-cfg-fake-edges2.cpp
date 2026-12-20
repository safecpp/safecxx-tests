// A match must not let borrow checking depend on the order in which patterns
// are tested: an arm after one that tests y.1 may be reached without y.1
// being tested, but a mutable borrow of y.1 used in a later arm still
// conflicts with the match.
//
// Rust's std::mem::drop is a function template drop here.
//
// Translated from rust-lang/rust tests/ui/nll/match-cfg-fake-edges2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T> void drop(T x) safe { }

void all_previous_tests_may_be_done((bool, bool)^ y) safe {
  bool^ r = ^y->1; // expected-note {{mutable borrow of 'y->1' created here}}
  // We don't actually test y.1 to select the second arm, but we don't want
  // borrowck results to be based on the order we match patterns.
  match(*y) { // expected-error {{cannot read 'y->1' while it is mutably borrowed}}
    [false, true] => void();
    // Borrowck must not know we don't test y.1 when y.0 is true.
    [true, _] => drop(r); // expected-note {{borrow later used here, through 'r'}}
    [false, _] => void();
  };

  // Fine in the other order.
  bool^ r2 = ^y->1;
  match(*y) {
    [true, _] => drop(r2);
    [false, true] => void();
    [false, _] => void();
  };
}

int main() safe { }
