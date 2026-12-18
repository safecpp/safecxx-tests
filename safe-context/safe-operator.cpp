// The safe-operator queries the safeness of an expression in an unevaluated
// context, like the noexcept-operator, and works in requires-clauses.
// Phase-1 version of proposal/safe.cxx without borrow types.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void s(int) safe;
void u(double);
void s_or_u(int) safe;
void s_or_u(double);

static_assert(safe(s(1)));
static_assert(!safe(u(1.0)));
static_assert(safe(s_or_u(1)));
static_assert(!safe(s_or_u(1.0)));
static_assert(safe(1 + 2));

template <typename F, typename... Args>
void spawn(F f, Args... args) safe requires(safe(f(args...)));
// expected-note-re@* 0+ {{{{.*}}}}

struct Foo {
  void operator()(int) const safe;
  void operator()(double) const;
};

void use() safe {
  Foo obj{};
  spawn(obj, 1);
  spawn(obj, 1.1);               // expected-error-re {{{{.*}}}}
}

// Value-dependent safe-specifier.
template <bool B>
void maybe_safe() safe(B);
static_assert(safe(maybe_safe<true>()));
static_assert(!safe(maybe_safe<false>()));
