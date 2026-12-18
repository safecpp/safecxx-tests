// A braced list initializes a 'std2::initializer_list<T>' parameter, as in
// Circle 226: the elements are built in an array that the list owns (they
// are not const, and the array has no destructor of its own); the list's
// fields are the start and end pointers and a borrow of the elements. The
// receiver relocates elements out and advances the list; the list's
// destructor destroys the ones left. Every element is destroyed once.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s

#feature on safety

namespace std2 {
template<class T+>
class initializer_list/(a) {
  T* unsafe _cur;
  T* _end;
  T^/a __phantom_data;

public:
  initializer_list(const initializer_list&) = delete;
  ~initializer_list() {
    for (; _cur != _end; ++_cur)
      _cur->~T();
  }
  unsigned long size(const self^) noexcept safe {
    return (unsigned long)(self->_end - self->_cur);
  }
  T* data(self^) noexcept safe { return self->_cur; }
  void advance(self^, unsigned long n) noexcept { self->_cur += n; }
};
}

int destroyed = 0;
int sum_destroyed = 0;

struct R {
  int x;
  ~R() { ++destroyed; sum_destroyed += x; }
};

// Takes the first element out of the list and keeps it.
struct TakeFirst {
  int first;
  unsigned long n;
  TakeFirst(std2::initializer_list<R> unsafe l) safe : first(0), n(l.size()) {
    unsafe {
      R* p = l^.data();
      first = p->x;
      p->~R();
      l^.advance(1);
    }
  }
};

// Leaves every element in the list.
struct Count {
  unsigned long n;
  Count(std2::initializer_list<R> unsafe l) safe : n(l.size()) { }
};

struct Ints {
  int s;
  Ints(std2::initializer_list<int> unsafe l) safe : s(0) {
    unsafe {
      int* p = l^.data();
      for (unsigned long i = 0; i < l.size(); ++i)
        s += p[i];
    }
  }
};

#ifdef ERRORS
void elements_not_const(std2::initializer_list<int> unsafe l) {
  int* p = l^.data(); // expected-no-diagnostics
  *p = 1;
}
#endif

int main() {
  {
    TakeFirst t { R{1}, R{2}, R{3} };
    if (t.first != 1 || t.n != 3) return 1;
    // R{1} by the receiver, R{2} and R{3} by the list.
    if (destroyed != 3 || sum_destroyed != 6) return 2;
  }
  destroyed = sum_destroyed = 0;
  {
    Count c { R{4}, R{5} };
    if (c.n != 2) return 3;
    if (destroyed != 2 || sum_destroyed != 9) return 4;
  }
  Ints i { 1, 2, 3, 4 };
  if (i.s != 10) return 5;
  return 0;
}
