// A virtual call through a borrow with '->': Sema looks for the dynamic
// class of the object to devirtualize the call, through the borrow as through
// a pointer. A non-const member through a shared borrow is an error, not a
// crash.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct It {
  virtual ~It();
  virtual void next(); // expected-note {{'next' declared here}}
  virtual bool valid() const;
};

struct Final final : It {
  void next() override;
  bool valid() const override;
};

bool shared(const It^ it) {
  it->next(); // expected-error {{'this' argument to member function 'next' has type 'const It', but function is not marked const}}
  return it->valid();
}

void mutable_borrow(It^ it) {
  it->next();
  (void)it->valid();
}

bool final_class(const Final^ f) {
  return f->valid();
}
