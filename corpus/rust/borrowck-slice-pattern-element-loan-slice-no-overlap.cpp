// Elements and subslices of a slice that two patterns name can be borrowed at
// once when they are different for every length that both patterns match.
//
// Rust's "nop(&[a, b, c])" is a call with the borrows as arguments.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-slice-pattern-element-loan-slice-no-overlap.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-slice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

void nop4(const int^ a, const int^ b, const int^ c, const int^ d) safe { }
void nop_subslice(const [int; dyn]^ _s) safe { }

// expected-no-diagnostics

void const_index_ok([int; dyn]^ s) safe {
  match(*s) {
    [^const first, ^const second, _, ^const fourth, ..] => match(mut *s) {
      [_, _, ^third, ..] => nop4(first, second, third, fourth);
      _ => {}
    };
    _ => {}
  };
}

void const_index_from_end_ok([int; dyn]^ s) safe {
  match(*s) {
    [.., ^const fourth, ^const third, _, ^const first] => match(mut *s) {
      [.., ^second, _] => nop4(first, second, third, fourth);
      _ => {}
    };
    _ => {}
  };
}

void const_index_mixed([int; dyn]^ s) safe {
  match(*s) {
    [.., _, ^const from_end4, ^const from_end3, _, ^const from_end1] => match(mut *s) {
      [^from_begin0, ..] => nop4(from_begin0, from_end1, from_end3, from_end4);
      _ => {}
    };
    _ => {}
  };
  match(*s) {
    [^const from_begin0, ^const from_begin1, _, ^const from_begin3, _, ..] => match(mut *s) {
      [.., ^from_end1] => nop4(from_begin0, from_begin1, from_begin3, from_end1);
      _ => {}
    };
    _ => {}
  };
}

void const_index_and_subslice_ok([int; dyn]^ s) safe {
  match(*s) {
    [^const first, ^const second, ..] => match(mut *s) {
      [_, _, ^tail @ ..] => {
        nop4(first, second, first, second);
        nop_subslice(tail);
      }
      _ => {}
    };
    _ => {}
  };
}

void const_index_and_subslice_from_end_ok([int; dyn]^ s) safe {
  match(*s) {
    [.., ^const second, ^const first] => match(mut *s) {
      [^tail @ .., _, _] => {
        nop4(first, second, first, second);
        nop_subslice(tail);
      }
      _ => {}
    };
    _ => {}
  };
}

int main() safe {
  [int; 4] v { 1, 2, 3, 4 };
  const_index_ok(^v);
  const_index_from_end_ok(^v);
  const_index_and_subslice_ok(^v);
  const_index_and_subslice_from_end_ok(^v);
}
