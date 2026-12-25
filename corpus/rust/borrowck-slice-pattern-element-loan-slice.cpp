// Elements and subslices of a slice that two patterns name conflict when they
// may be the same elements, whether they are counted from the start or the end.
//
// Rust's "nop(&[a, b, c])" is a call with the borrows as arguments.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-slice-pattern-element-loan-slice.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-slice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

void nop4(const int^ a, const int^ b, const int^ c, const int^ d) safe { }
void nop_subslice(const [int; dyn]^ _s) safe { }

void const_index_err([int; dyn]^ s) safe {
  match(*s) {
    [^const first, ^const second, ..] => match(mut *s) {
      [_, ^second2, ^third, ..] => nop4(first, second, second2, third); // expected-error {{while it is borrowed}}
      _ => {}
    };
    _ => {}
  };
}

void const_index_from_end_err([int; dyn]^ s) safe {
  match(*s) {
    [.., ^const fourth, ^const third, _, ^const first] => match(mut *s) {
      [.., ^third2, _, _] => nop4(first, third, third2, fourth); // expected-error {{while it is borrowed}}
      _ => {}
    };
    _ => {}
  };
}

void const_index_mixed([int; dyn]^ s) safe {
  match(*s) {
    [.., _, ^const from_end4, ^const from_end3, _, ^const from_end1] => {
      match(mut *s) {
        [_, ^from_begin1, ..] => nop4(from_begin1, from_end1, from_end3, from_end4); // expected-error {{while it is borrowed}}
        _ => {}
      };
      match(mut *s) {
        [_, _, ^from_begin2, ..] => nop4(from_begin2, from_end1, from_end3, from_end4); // expected-error {{while it is borrowed}}
        _ => {}
      };
      match(mut *s) {
        [_, _, _, ^from_begin3, ..] => nop4(from_begin3, from_end1, from_end3, from_end4); // expected-error {{while it is borrowed}}
        _ => {}
      };
    }
    _ => {}
  };
  match(*s) {
    [^const from_begin0, ^const from_begin1, _, ^const from_begin3, _, ..] => {
      match(mut *s) {
        [.., ^from_end2, _] => nop4(from_begin0, from_begin1, from_begin3, from_end2); // expected-error {{while it is borrowed}}
        _ => {}
      };
      match(mut *s) {
        [.., ^from_end3, _, _] => nop4(from_begin0, from_begin1, from_begin3, from_end3); // expected-error {{while it is borrowed}}
        _ => {}
      };
      match(mut *s) {
        [.., ^from_end4, _, _, _] => nop4(from_begin0, from_begin1, from_begin3, from_end4); // expected-error {{while it is borrowed}}
        _ => {}
      };
    }
    _ => {}
  };
}

void const_index_and_subslice_err([int; dyn]^ s) safe {
  match(*s) {
    [^const first, ^const second, ..] => match(mut *s) {
      [_, ^tail @ ..] => { // expected-error {{while it is borrowed}}
        nop4(first, second, first, second);
        nop_subslice(tail);
      }
      _ => {}
    };
    _ => {}
  };
}

void const_index_and_subslice_from_end_err([int; dyn]^ s) safe {
  match(*s) {
    [.., ^const second, ^const first] => match(mut *s) {
      [^tail @ .., _] => { // expected-error {{while it is borrowed}}
        nop4(first, second, first, second);
        nop_subslice(tail);
      }
      _ => {}
    };
    _ => {}
  };
}

void subslices([int; dyn]^ s) safe {
  match(*s) {
    [_, _, _, ^const s1 @ ..] => match(mut *s) {
      [^s2 @ .., _, _, _] => { // expected-error {{while it is borrowed}}
        nop_subslice(s1);
        nop_subslice(s2);
      }
      _ => {}
    };
    _ => {}
  };
}

int main() safe {
  [int; 4] v { 1, 2, 3, 4 };
  const_index_err(^v);
  const_index_from_end_err(^v);
  const_index_and_subslice_err(^v);
  const_index_and_subslice_from_end_err(^v);
  subslices(^v);
}
