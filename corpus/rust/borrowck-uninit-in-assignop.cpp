// A compound assignment reads its left operand, so applying one to an
// uninitialized variable is rejected, for every compound operator.
//
// Rust shadows x with a new "let x" before each operator; here each
// declaration is in its own block.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-uninit-in-assignop.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int main() safe {
  { int x;   // expected-note {{'x' declared here}}
    x += 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;   // expected-note {{'x' declared here}}
    x -= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;   // expected-note {{'x' declared here}}
    x *= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;   // expected-note {{'x' declared here}}
    x /= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;   // expected-note {{'x' declared here}}
    x %= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;   // expected-note {{'x' declared here}}
    x ^= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;   // expected-note {{'x' declared here}}
    x &= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;   // expected-note {{'x' declared here}}
    x |= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;    // expected-note {{'x' declared here}}
    x <<= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}

  { int x;    // expected-note {{'x' declared here}}
    x >>= 1; } // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}
