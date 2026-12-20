// Simple borrow checking cases: returning a borrow of a local, reading or
// moving a variable while it is mutably borrowed, and a borrow kept alive
// through a function whose signature relates two lifetimes.
//
// Rust moves a &mut by "let z = x;"; copying a T^ reborrows it here, which
// conflicts with the earlier borrow in the same way. Rust's "let s = &mut 1;"
// borrows a temporary; here the 1 is a named local.
//
// Translated from rust-lang/rust tests/ui/nll/polonius/polonius-smoke-test.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto return_ref_to_local() safe -> const int^/static {
  int x = 0;
  return ^const x; // expected-error {{'x' goes out of scope while it is still borrowed}}
                   // expected-note@-1 {{shared borrow of 'x' created here}}
                   // expected-warning@-2 {{address of stack memory associated with local variable 'x' returned}}
}

void use_while_mut() safe {
  int x = 0;
  int^ y = ^x; // expected-note {{mutable borrow of 'x' created here}}
  int z = x;   // expected-error {{cannot read 'x' while it is mutably borrowed}}
  int^ w = y;  // expected-note {{borrow later used here, through 'y'}}
}

auto use_while_mut_fr(int^ x) safe -> int^ {
  int^ y = ^*x; // expected-note {{mutable borrow of '*x' created here}}
  int^ z = x;   // expected-error {{cannot mutably borrow '*x' while it is mutably borrowed}}
  return y;     // expected-note {{borrow later used here, through 'y'}}
}

// DIFFERS from rustc: rustc with Polonius (both revisions of the source test)
// accepts writing *x on the path where y was not returned; this compiler
// rejects it, as rustc's default borrow checker (NLL) does.
auto position_dependent_outlives(int^ x, bool cond) safe -> int^ {
  int^ y = ^*x; // expected-note 2 {{mutable borrow of '*x' created here}}
  if (cond) {
    return y;
  } else {
    *x = 0;     // expected-error {{cannot write to '*x' while it is mutably borrowed}}
    return x;   // expected-error {{cannot mutably borrow '*x' while it is mutably borrowed}}
                // expected-note@-1 {{borrow later used here, through 'x'}}
  }
}

auto foo/(a, b)(int^ const/a ^/b p) safe -> const int^/b {
  return *p;
}

// Check that we create constraints for well-formedness of function arguments
void well_formed_function_inputs() safe {
  int one = 1;
  int^ s = ^one;
  int^ r = ^*s;                  // expected-note {{mutable borrow of '*s' created here}}
  const int^ tmp = foo(^const r);
  int^ s2 = s;                   // expected-error {{cannot mutably borrow '*s' while it is mutably borrowed}}
  int t = *tmp;                  // expected-note {{borrow later used here, through 'tmp'}}
}

int main() safe { }
