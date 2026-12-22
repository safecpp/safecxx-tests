// A lambda can be declared safe; its body is then checked like any safe
// function, and calling it is allowed in a safe context.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++23 -fsyntax-only -Xclang -verify %s

#feature on safety

void use_lambdas(int *p) safe {
  auto checked = [](int x) safe { return x + 1; };
  int a = checked(1);

  auto no_params = [] safe { return 2; };
  int b = no_params();

  auto with_noexcept = [](int x) noexcept safe { return x; };
  int c = with_noexcept(3);

  auto bad = [](int *q) safe {
    return *q; // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  };
  (void)bad;

  // The body of a lambda that is not safe is not checked, but calling it
  // from a safe context is unsafe.
  auto legacy = [](int *q) { return *q; };
  int d = legacy(p); // expected-error {{calling 'operator()', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}

  unsafe { d = legacy(p); }
  (void)(a + b + c + d);
}

// A captureless safe lambda converts to a pointer to a safe function.
void (*to_safe_pointer)() safe = []() safe {};

static_assert(safe([]() safe {}()));
static_assert(!safe([]() {}()));

// The conditional form, with a dependent condition.
template <bool B> constexpr bool lambda_is_safe() {
  auto l = []() safe(B) {};
  return safe(l());
}
static_assert(lambda_is_safe<true>());
static_assert(!lambda_is_safe<false>());

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@25 {{the lambda is declared here without 'safe'}}
