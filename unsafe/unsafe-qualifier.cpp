// The 'unsafe' type qualifier: it is written before or after the type or
// after a '*', makes a distinct type that template arguments and deduction
// preserve, prints after the cv-qualifiers, and is ignored by binding and
// conversions. Where 'unsafe' can only be a declarator-id it is still an
// identifier.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note %s

#feature on safety

template<class T, class U> struct is_same {
  static constexpr bool value = false;
};
template<class T> struct is_same<T, T> {
  static constexpr bool value = true;
};

unsafe int a = 0;
int unsafe b = 0;
int* unsafe p = nullptr;
unsafe int* pu = nullptr;
const unsafe int c = 1;

static_assert(!is_same<unsafe int, int>::value);
static_assert(is_same<unsafe int, int unsafe>::value);
static_assert(is_same<decltype(a), unsafe int>::value);
static_assert(is_same<decltype(b), unsafe int>::value);
static_assert(is_same<decltype(p), int* unsafe>::value);
static_assert(!is_same<decltype(p), int*>::value);
static_assert(is_same<decltype(pu), unsafe int*>::value);
static_assert(is_same<unsafe const int, const unsafe int>::value);
static_assert(is_same<decltype(c), int const unsafe>::value);

// Template arguments keep the qualifier, and by-value deduction drops it
// like the cv-qualifiers.
template<class T> struct Box { T t; };
static_assert(!is_same<Box<unsafe int>, Box<int>>::value);
static_assert(is_same<decltype(Box<unsafe int>().t), unsafe int>::value);

template<class T> T* deduce_ptr(T* p);
template<class T> T deduce_val(T v);
static_assert(is_same<decltype(deduce_ptr(pu)), unsafe int*>::value);
static_assert(is_same<decltype(deduce_val(a)), int>::value);

template<class T> using add_unsafe = unsafe T;
static_assert(is_same<add_unsafe<int*>, int* unsafe>::value);

// The qualifier does not affect binding or conversions.
void conversions(int x, unsafe int u) {
  int& r1 = mut u;
  unsafe int& r2 = mut x;
  const int& r3 = u;
  int* p1 = &u;
  unsafe int* p2 = &x;
  int y = u;
  unsafe int z = x;
  (void)r1; (void)r2; (void)r3; (void)p1; (void)p2; (void)y; (void)z;
}

// Printing.
void printing(unsafe int u, int* unsafe q, const unsafe int cu) {
  Box<int> b1 = u;   // expected-error {{no viable conversion from 'unsafe int' to 'Box<int>'}}
  Box<int> b2 = q;   // expected-error {{no viable conversion from 'int *unsafe' to 'Box<int>'}}
  Box<int> b3 = cu;  // expected-error {{no viable conversion from 'const unsafe int' to 'Box<int>'}}
  Box<int> b4 = &u;  // expected-error {{no viable conversion from 'unsafe int *' to 'Box<int>'}}
  Box<unsafe int> b5 = 1.5; // expected-error {{no viable conversion from 'double' to 'Box<unsafe int>'}}
}

// A reference cannot be unsafe-qualified.
void reference(int x) {
  const int& unsafe r = x; // expected-error {{'unsafe' qualifier may not be applied to a reference}}
}

// 'unsafe' remains an identifier where it names a declaration.
int unsafe;
void identifier() {
  int unsafe = 1;
  unsafe = 2;
  int unsafe2 = unsafe + 1;
  (void)unsafe2;
}
