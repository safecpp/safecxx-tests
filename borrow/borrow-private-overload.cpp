// A call through a borrow to a private overloaded member function is
// access-checked against the borrowed class.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

class Num {
public:
  void Assign(const Num^ other);

private:
  int& Raw(int i);
  int Raw(int i) const;
  int v_[4];
};

void Num::Assign(const Num^ other) {
  for (int i = 0; i < 4; ++i)
    Raw(i) = other.Raw(i);
}

