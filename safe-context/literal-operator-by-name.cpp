// The literal syntax passes a literal operator the literal's own array, so
// a safe literal operator may read through its pointer parameter. Calling
// it by name could pass any pointer, so in a safe context that is an unsafe
// operation; in an unsafe block, and through the literal syntax, it is not.
// A literal operator that takes no pointer is called by name as any
// function is.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

using size_t = decltype(sizeof 0);

size_t operator""_len(const char* p, size_t n) safe {
  unsafe { return p[0] ? n : 0; }
}

size_t operator""_raw(const char* p) safe {
  unsafe { return p[0] == '1' ? 1 : 0; }
}

int operator""_twice(unsigned long long v) safe { return static_cast<int>(2 * v); }

size_t by_literal() safe {
  return "abc"_len + 12_raw + static_cast<size_t>(4_twice);
}

size_t by_name(const char* p) safe {
  size_t a = operator""_len(p, 3); // expected-error {{calling a literal operator that takes a pointer by name, rather than through a literal, is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  size_t b = operator""_raw(p); // expected-error {{calling a literal operator that takes a pointer by name, rather than through a literal, is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  int c = operator""_twice(2);
  unsafe { size_t d = operator""_len(p, 3); }
  return a + b + static_cast<size_t>(c) + d;
}
