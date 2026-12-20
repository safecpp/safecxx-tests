// An iterator that hands out mutable borrows, or that owns what it has not
// yet handed out, must not be copyable: two copies of a slice_iterator<int>
// would yield the same int^ twice, and two copies of a vector's
// into_iterator would each drop the remaining elements and free the buffer.
// An iterator of shared borrows copies freely. See UNSAFE_AUDIT.md, B2 and
// B9.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void mutable_slice_iterator_copied() safe {
  std2::vector<int> v { 1, 2, 3 };
  std2::slice_iterator<int> a(mut v.slice());
  std2::slice_iterator<int> b = cpy a; // expected-error-re {{{{(call to (implicitly-)?deleted|no matching constructor)}}}}
}

void shared_slice_iterator_copied() safe {
  std2::vector<int> v { 1, 2, 3 };
  std2::slice_iterator<const int> a(v.slice());
  std2::slice_iterator<const int> b = cpy a;
  std2::slice_iterator<const int> c = a;
}

void into_iterator_copied() safe {
  std2::vector<std2::string> v;
  mut v.push_back(std2::string("owned"));
  auto it = impl<std2::vector<std2::string>, std2::make_iter>::iter(rel v);
  auto it2 = cpy it; // expected-error-re {{{{(call to (implicitly-)?deleted|no matching constructor)}}}}
}

// Iterating a borrow of an iterator over mutable elements takes the elements
// it has not yielded, so it yields none of them again; through a shared
// borrow it is refused, since the copy would alias them.
int mutable_slice_iterator_borrowed() safe {
  int a[3] { 1, 2, 3 };
  std2::slice_iterator<int> it(^a);
  int n = 0;
  for (int^ x : ^it) { *x += 1; ++n; }
  if (mut it.next().is_some()) return -1;
  return n;
}

void mutable_slice_iterator_shared() safe {
  int a[3] { 1, 2, 3 };
  std2::slice_iterator<int> it(^a);
  for (const int^ x : it) (void)x; // expected-error@*:* {{a slice_iterator of mutable elements can't be iterated through a shared borrow}} expected-error@*:* {{call to implicitly-deleted copy constructor}}
}
