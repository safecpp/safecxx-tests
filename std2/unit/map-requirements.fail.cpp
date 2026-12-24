// What std2's containers require of their element and key types, and of
// the callables passed to them: a container of mutable borrows has no copy,
// a copy must be written `cpy`, map::for_each takes only a safe callable,
// the key of a map or set needs `<` or an ordered impl, and the key of an unordered_map needs
// a std2::hash, which it has through a specialization or a hashable impl.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct plain { int x; };

struct equal_only {
  int x;
  bool operator==(self const^, equal_only const^ rhs) safe { return self->x == rhs->x; }
};

// A mutable borrow can't be copied through the shared borrow a copy reads
// from, so these containers have no copy constructor.
void copy_map() safe {
  std2::map<int, int^> m{};
  std2::map<int, int^> c = cpy m; // expected-error {{no matching constructor for initialization of 'std2::map<int, int ^>'}}
}

void copy_unordered_map() safe {
  std2::unordered_map<int, int^> m{};
  std2::unordered_map<int, int^> c = cpy m; // expected-error {{no matching constructor for initialization of 'std2::unordered_map<int, int ^>'}}
}

void copy_set() safe {
  std2::set<int^> s{};
  std2::set<int^> c = cpy s; // expected-error {{no matching constructor for initialization of 'std2::set<int ^>'}}
}

void copy_unordered_set() safe {
  std2::unordered_set<int^> s{};
  std2::unordered_set<int^> c = cpy s; // expected-error {{no matching constructor for initialization of 'std2::unordered_set<int ^>'}}
}

void copy_deque() safe {
  std2::deque<int^> d{};
  std2::deque<int^> c = cpy d; // expected-error {{no matching constructor for initialization of 'std2::deque<int ^>'}}
}

void copy_queue() safe {
  std2::queue<int^> q{};
  std2::queue<int^> c = cpy q; // expected-error {{no matching constructor for initialization of 'std2::queue<int ^>'}}
}

// A copy that allocates is never implicit.
void implicit_copy() safe {
  std2::deque<int> d{};
  std2::deque<int> c = d; // expected-error {{implicit copy from an lvalue of type 'std2::deque<int>' is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
  std2::map<int, int> m{};
  std2::map<int, int> n = m; // expected-error {{implicit copy from an lvalue of type 'std2::map<int, int>' is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
  std2::unordered_map<int, int> u{};
  std2::unordered_map<int, int> w = u; // expected-error {{implicit copy from an lvalue of type 'std2::unordered_map<int, int>' is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
}

void for_each_needs_safe() safe {
  std2::map<int, int> m{};
  mut m.for_each([](const int^ key, int^ value) { }); // expected-error {{no matching member function for call to 'for_each'}}
}

// for_each passes a shared borrow of the key and a mutable one of the value.
void for_each_signature() safe {
  std2::map<int, int> m{};
  mut m.for_each([](int^ key, int^ value) safe { }); // expected-error {{no matching member function for call to 'for_each'}}
}

void unordered_key_needs_hash() safe {
  std2::unordered_map<equal_only, int> m{};
  mut m.insert(equal_only{1}, 1); // expected-note {{in instantiation of member function 'std2::unordered_map<equal_only, int>::insert' requested here}}
}

void map_key_needs_less() safe {
  std2::map<plain, int> m{};
  mut m.insert(plain{1}, 1); // expected-note {{in instantiation of member function 'std2::map<plain, int>::insert' requested here}} expected-note {{in instantiation of member function 'std2::map<plain, int>::insert' requested here}}
}

// Diagnostics reported inside the header, at any line of it.
// expected-error@std2/core.h:* 1 {{no matching function for call to object of type 'hash<equal_only>'}}
// expected-error@std2/core.h:* 1 {{invalid operands to binary expression ('const plain' and 'const plain')}}
// expected-error@std2/core.h:* 1 {{no matching function for call to 'less_than'}}
// expected-note@std2/core.h:* 1 {{in instantiation of function template specialization 'std2::detail::less_than<plain>' requested here}}
// expected-note@std2/core.h:* 1 {{candidate template ignored: substitution failure [with T = plain]}}
// expected-note@std2/core.h:* 6 {{because 'is_clone_v<int ^>' evaluated to false}}
// expected-note@std2/core.h:* 1 {{because 'safe(mut g(k, v))' evaluated to false}}
// expected-note@std2/core.h:* 1 {{because 'safe(mut g(k, v))' would be invalid: no matching function for call to object of type '}}
// expected-note@std2/core.h:* 6 {{candidate constructor not viable: constraints not satisfied}}
// expected-note@std2/core.h:* 6 {{candidate constructor not viable: requires 0 arguments, but 1 was provided}}
// expected-note@std2/core.h:* 2 {{candidate template ignored: constraints not satisfied [with F =}}
// expected-note@std2/core.h:* 1 {{in instantiation of function template specialization 'std2::detail::key_before<plain, plain>' requested here}}
// expected-note@std2/core.h:* 1 {{in instantiation of function template specialization 'std2::detail::key_after<plain, plain>' requested here}}
// expected-note@std2/core.h:* 1 {{in instantiation of member function 'std2::map<plain, int>::lower_bound' requested here}}
// expected-note@std2/core.h:* 1 {{in instantiation of function template specialization 'std2::map<plain, int>::found<plain>' requested here}}
// expected-note@std2/core.h:* 1 {{in instantiation of function template specialization 'std2::map<plain, int>::first_not_before<plain>' requested here}}
// expected-note@std2/core.h:* 1 {{in instantiation of function template specialization 'std2::unordered_map<equal_only, int>::bucket_of<equal_only>' requested here}}
// expected-note@std2/core.h:* 1 {{candidate function not viable: constraints not satisfied}}
// expected-note@std2/core.h:* 1 {{because 'impl<equal_only, hashable>' evaluated to false}}
