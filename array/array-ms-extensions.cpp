// With Microsoft extensions on, as they are for a Windows target, a '[' at
// the start of a parameter or a declaration can open a Microsoft attribute
// such as '[in]'. An array or slice type '[T; N]' / '[T; dyn]' there is still
// a type, and a Microsoft attribute is still skipped.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -fms-extensions -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only --target=x86_64-windows-msvc -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

// First and later parameters, with and without a lifetime.
template<class T>
int first/(a)([T; dyn]^/a s, int n) safe;
template<class T, decltype(sizeof 0) N>
int later/(a)(int n, const [T; N]^/a s) safe;
int plain([int; 3] a, [int; dyn]^ s) safe;

static_assert(same<decltype(plain), int([int; 3], [int; dyn]^) safe>);

struct S {
  [int; 4] member;
  int method([int; dyn]^ s) safe;
};

void locals() safe {
  [int; 2] a = {1, 2};
  [int; dyn]^ s = ^a;
}

// A Microsoft attribute before a parameter is skipped as it is without the
// safety feature.
int attributed([in] int n, [out] int *p);
