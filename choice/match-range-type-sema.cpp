// Errors and exhaustiveness for range and type patterns, and how they print.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPRINT -Xclang -ast-print %s \
// RUN:   | FileCheck %s

#feature on safety

choice num {
  small(short),
  wide(long long),
  wide2(long long)
};

enum class color { red, green };

#ifdef PRINT
// CHECK-LABEL: int print(int x, num n)
// CHECK: ..-1 => 1;
// CHECK: 0..=9 => 2;
// CHECK: 10..100 => 3;
// CHECK: 100.. => 4;
int print(int x, num n) {
  int a = match(x) {
    ..-1 => 1;
    0..=9 => 2;
    10..100 => 3;
    100.. => 4;
    _ => 5;
  };
  // CHECK: {long long}(y @ ..=5) => 1;
  // CHECK: {short} => 2;
  int b = match(n) {
    {long long}(y @ ..=5) => 1;
    {short} => 2;
    _ => 3;
  };
  return a + b;
}
#else

int empty(int x) {
  return match(x) {
    5..5 => 1;  // expected-error {{range pattern matches no value: 5 is not less than 5}}
    _ => 0;
  };
}

int empty_closed(int x) {
  return match(x) {
    6..=5 => 1;  // expected-error {{range pattern matches no value: 6 is greater than 5}}
    _ => 0;
  };
}

int empty_unsigned(unsigned x) {
  return match(x) {
    ..0 => 1;  // expected-error {{range pattern matches no value: 0 is not less than 0}}
    _ => 0;
  };
}

int not_integer(color c) {
  return match(c) {
    0..1 => 1;  // expected-error {{a range pattern cannot match a value of type 'color'; it must be an integer type}}
    _ => 0;
  };
}

int type_not_choice(int x) {
  return match(x) {
    {int} => 1;  // expected-error {{a type pattern for 'int' cannot match a value of type 'int', which is not a choice type}}
    _ => 0;
  };
}

int no_alternative(num n) {
  return match(n) {
    {int} => 1;  // expected-error {{no alternative of 'num' has a payload of type 'int'}}
    _ => 0;
  };
}

// Ranges alone never cover a type.
int ranges_not_exhaustive(int x) {
  return match(x) {  // expected-error {{match is not exhaustive: pattern '10' is not covered}}
    ..0 => 1;
    0..10 => 2;
    11.. => 3;
  };
}

int type_not_exhaustive(num n) {
  return match(n) {  // expected-error {{match is not exhaustive: pattern '.small(_)' is not covered}}
    {long long} => 1;
  };
}

int type_payload_not_exhaustive(num n) {
  return match(n) {  // expected-error {{match is not exhaustive: pattern '.wide(_)' is not covered}}
    {long long}(0..) => 1;
    .small(_) => 2;
  };
}

// A value inside an earlier range is unreachable.
int unreachable(int x) {
  return match(x) {
    0..10 => 1;
    5 => 2;  // expected-warning {{unreachable match arm}}
    _ => 3;
  };
}

// A type pattern after the alternatives it names is unreachable.
int unreachable_type(num n) {
  return match(n) {
    .wide(_) | .wide2(_) => 1;
    {long long} => 2;  // expected-warning {{unreachable match arm}}
    _ => 3;
  };
}

#endif
