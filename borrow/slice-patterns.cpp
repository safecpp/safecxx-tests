// The borrow checker's view of slice patterns: the parts that one pattern
// binds are disjoint, and bound parts keep the slice or array borrowed. The
// overlap of parts that two patterns name is tested by
// corpus/rust/borrowck-slice-pattern-element-loan-slice*.cpp.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

void use(const int^ a) safe {}
void use_all(const [int; dyn]^ a) safe {}

// Parts of one pattern can all be borrowed mutably at once.
void disjoint([int; dyn]^ s, [int; 5]^ a) safe {
  match(mut *s) {
    [^a, ^b, ^r @ .., ^c, ^d] => { *a = 1; *c = *d; use_all(r); *b = 2; use(a); use(d); use_all(r); }
    _ => {}
  };
  match(mut *a) {
    [^a, ^r @ .., ^d] => { *a = 1; use_all(r); *d = 2; use_all(r); use(a); }
  };
}

// A part can be returned with the lifetime of the borrow it came through.
auto head_tail/(a)([int; dyn]^/a v) safe -> (int^/a, [int; dyn]^/a) {
  return match(mut *v) {
    [^head, ^tail @ ..] => (head, tail);
    [] => return head_tail(v);
  };
}
auto wrong/(a, b)([int; dyn]^/a v, [int; dyn]^/b w) safe -> [int; dyn]^/b {
  return match(mut *v) {
    [_, ^tail @ ..] => tail; // expected-error {{/a must outlive /b}}
    [] => w;
  };
}
[int; dyn]^/static escapes() safe {
  [int; 3] a{1, 2, 3};
  return match(mut a) { [_, ^tail @ ..] => tail; }; // expected-error {{'a' goes out of scope while it is still borrowed}}
}

// The elements of an array that the rest leaves out aren't borrowed by it.
void array_parts() safe {
  [int; 4] a{1, 2, 3, 4};
  match(mut a) {
    [_, ^r @ .., _] => {
      a[0] = 5;
      a[3] = 6;
      a[2] = 7; // expected-error {{cannot write to 'a[2]' while it is mutably borrowed}}
      use_all(r);
    }
  };
}
// Any element of a slice may be one of the rest.
void slice_parts([int; dyn]^ s, int i) safe {
  match(mut *s) {
    [_, ^r @ ..] => {
      s[0] = 5; // expected-error {{while it is mutably borrowed}}
      use_all(r);
    }
    [] => {}
  };
}

// Testing a pattern reads the elements that it tests, and no others.
void tests() safe {
  [int; 4] a{1, 2, 3, 4};
  int^ last = ^a[3];
  match(a) { [1, ..] => {} _ => {} };
  match(a) { [.., 4] => {} _ => {} }; // expected-error {{while it is mutably borrowed}}
  *last = 5;
}
