// The implicit copy assignment of a class whose copy constructor takes a
// borrow, 'X(const X^)', assigns the members. Unlike with a copy constructor
// that takes a reference, using it is not deprecated.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions -Wdeprecated-copy -Werror %s -o %t
// RUN: %t

#feature on safety

struct Value {
  int x;
  int y;
  Value(int x, int y) safe : x(x), y(y) {}
  Value(Value const^ rhs) safe : x(rhs->x), y(rhs->y) {}
};

template<class T>
struct Holder {
  T value;
  Holder(T v) safe : value(v) {}
  Holder(Holder const^ rhs) safe requires(sizeof(T) > 0) : value(rhs->value) {}
};

int run() safe {
  Value a(1, 2);
  Value b(3, 4);
  a = cpy b;
  b = Value(5, 6);
  Holder<int> h(7);
  h = Holder<int>(8);
  return a.x == 3 && a.y == 4 && b.x == 5 && b.y == 6 && h.value == 8 ? 0 : 1;
}

int main() { return run(); }
