// In a method of an impl whose self type is a class with one lifetime
// parameter, a lifetime left out of the return type is that class lifetime,
// not the borrow of self: the items of an iterator are borrowed from what
// the iterator reads, so several can be held while it is stepped. A class
// template that holds such an iterator shares its lifetime with the item
// type it names through the impl, so it can hand the items on.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T> using Opt = std2::optional<T>;

struct ints/(a) {
  const [int; dyn]^/a s;
  unsigned long i;
  Opt<const int^/a> next(self^) safe {
    const [int; dyn]^/a s = self->s;
    if (self->i >= (*s)~length) return .none;
    unsigned long i = self->i;
    ++self->i;
    return .some(^const s[i]);
  }
};

impl ints : std2::iterator {
  using item_type = const int^;
  Opt<item_type> next(self^) safe override { return self.next(); }
};

// Two items alive at once, with the iterator stepped between them.
int two(ints^ it) safe {
  const int^ a = impl<ints, std2::iterator>::next(it).unwrap();
  const int^ b = impl<ints, std2::iterator>::next(it).unwrap();
  return *a + *b;
}

// A class template over any iterator hands its items on.
template<class I>
struct wrap {
  I it_;
  using item_type = typename impl<I, std2::iterator>::item_type;
  Opt<item_type> next(self^) safe { return impl<I, std2::iterator>::next(^self->it_); }
  item_type first(self^) safe { return impl<I, std2::iterator>::next(^self->it_).unwrap(); }
};

int through(wrap<ints>^ w) safe {
  const int^ a = w.first();
  const int^ b = w.first();
  return *a + *b;
}

// The items still borrow the data: it can't change while one is in use.
void data_stays_borrowed() safe {
  [int; 3] data = { 1, 2, 3 };
  ints it{ ^const data, 0 }; // expected-note {{shared borrow of 'data' created here}}
  const int^ a = impl<ints, std2::iterator>::next(^it).unwrap();
  mut data[0] = 9;           // expected-error {{cannot write to 'data.__elems[0]' while it is borrowed}}
  int x = *a;                // expected-note {{borrow later used here}}
}
