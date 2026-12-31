// Safe code cannot throw and has no handlers: a throw-expression and a try
// block are errors in a safe context, and are allowed in an unsafe block
// and in a function that is not safe.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void may_throw();

void throws() safe {
  throw 1; // expected-error {{throwing an exception is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void rethrows() safe {
  unsafe {
    try {
      may_throw();
    } catch (...) {
      throw;
    }
  }
}

int handles() safe {
  try { // expected-error {{a try block is unsafe in a safe context}}
    return 1;
  } catch (...) {
    return 2;
  }
}

int conditional(bool b) safe {
  return b ? 1 : throw 2; // expected-error {{throwing an exception is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

auto lambda = []() safe {
  throw 3; // expected-error {{throwing an exception is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
};

// Not safe: unrestricted.
int legacy(bool b) {
  try {
    if (b) throw 1;
    may_throw();
  } catch (int) {
    return 1;
  }
  return 0;
}

template<class T>
T in_template(T x) safe {
  if (x == T()) throw x; // expected-error {{throwing an exception is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  return x;
}
int use_template() safe { return in_template(1); } // expected-note {{in instantiation of function template specialization 'in_template<int>' requested here}}
