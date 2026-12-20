// Matching on a value that is mutably borrowed is rejected, both for the
// discriminant read and for a binding that reads the payload.
//
// Both functions are rejected, as by rustc, but the errors fall on other
// lines. rustc reports the match and each arm whose binding reads the
// operand, the unreachable ones included. This compiler reports the match,
// the discriminant read in the first arm that tests it, and the reachable
// binding; it warns that the later arms are unreachable and doesn't check
// them.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-match-already-borrowed.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

choice Foo {
  A(int),
  B
};

// Stands for Rust's drop(p): a use of the borrow.
template <class T>
void drop(T) safe {}

// DIFFERS from rustc: rustc also reports the use of the operand in an arm
// after an irrefutable one (`Foo::A(x)`, `y`); this compiler warns that the
// arm is unreachable and doesn't check it.
void match_enum() safe {
  Foo foo = Foo::B();
  Foo^ p = ^foo; // expected-note {{mutable borrow of 'foo' created here}}
  int _ = match(foo) { // expected-error {{cannot read 'foo' while it is mutably borrowed}}
    .B => 1;
    _ => 2;
    .A(x) => x; // expected-warning {{unreachable match arm}}
  };
  drop(p); // expected-note {{borrow later used here, through 'p'}}
}

int main() safe {
  int x = 1;
  int^ r = ^x; // expected-note {{mutable borrow of 'x' created here}}
  int _ = match(x) {
    x => x + 1; // expected-error {{cannot read 'x' while it is mutably borrowed}}
    y => y + 2; // expected-warning {{unreachable match arm}}
  };
  drop(r); // expected-note {{borrow later used here, through 'r'}}
}
