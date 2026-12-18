// 'return x;' relocates a local or by-value parameter whose type is destroyed
// in the callee when the function returns that same type. Anything else is
// returned the C++ way.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct res {
  res();
  res(const res &) = delete; // expected-note 2 {{marked deleted here}}
  ~res();
};

struct base {
  virtual ~base();
};
struct derived : base {
  derived();
  derived(const derived &) = delete;
};

res local() {
  res r;
  return r;
}

res param(res r) { return r; }

res parens() {
  res r;
  return (r);
}

auto deduced() {
  res r;
  return r;
}

// A capture is not the lambda's own local.
void capture() {
  res r;
  auto f = [&r]() -> res {
    return r; // expected-error {{call to deleted constructor of 'res'}}
  };
}

// A reference names an object owned elsewhere.
res reference(res &r) {
  return r; // expected-error {{call to deleted constructor of 'res'}}
}

// A conversion to another type is not a relocation of the local.
base converted() {
  derived d;
  return d;
}
