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

// DIFFERS from rustc: in the second match ("fine in the other order") rustc
// accepts reading *y while y.1 is mutably borrowed by r2, because the match
// reads only the parts of *y its patterns test; this compiler rejects it, as
// the match operand reads all of *y. In the first match it also reports the
// test of y.1 in the first arm, besides the match itself.
void all_previous_tests_may_be_done((bool, bool)^ y) safe {
  bool^ r = ^y->1; // expected-note 2 {{mutable borrow of 'y->1' created here}}
  // We don't actually test y.1 to select the second arm, but we don't want
  // borrowck results to be based on the order we match patterns.
  match(*y) { // expected-error {{cannot read '*y' while it is mutably borrowed}}
    [false, true] => void(); // expected-error {{cannot read 'y->1' while it is mutably borrowed}}
    // Borrowck must not know we don't test y.1 when y.0 is true.
    [true, _] => drop(r); // expected-note 2 {{borrow later used here, through 'r'}}
    [false, _] => void();
  };

  // Fine in the other order.
  bool^ r2 = ^y->1; // expected-note {{mutable borrow of 'y->1' created here}}
  match(*y) { // expected-error {{cannot read '*y' while it is mutably borrowed}}
    [true, _] => drop(r2); // expected-note {{borrow later used here, through 'r2'}}
    [false, true] => void();
    [false, _] => void();
  };
}

int main() safe { }
