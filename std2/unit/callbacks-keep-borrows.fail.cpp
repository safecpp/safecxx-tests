// The algorithms that move elements around give a comparison or predicate
// borrows that end with the call, so it can't keep one that would outlive the
// element. Only the error is checked; it names a line of the header.
// REQUIRES: safecxx, safecxx-borrowck
// RUN: not %safecxx -std=c++20 -fsyntax-only -DUSE='std2::sort(mut v.slice(), rel f)' %s 2>&1 | FileCheck %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -DUSE='std2::partial_sort(mut v.slice(), 1, rel f)' %s 2>&1 | FileCheck %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -DUSE='std2::nth_element(mut v.slice(), 1, rel f)' %s 2>&1 | FileCheck %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -DUSE='std2::stable_sort(mut v.slice(), rel f)' %s 2>&1 | FileCheck %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -DUSE='mut v.retain_mut(rel g)' %s 2>&1 | FileCheck %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -DUSE='std2::split_iterator<int, keeps_shared> i(mut v.slice(), rel h); mut i.next()' %s 2>&1 | FileCheck %s
// CHECK: error: lifetime may not live long enough

#feature on safety
#include <std2.h>

using std2::vector;

struct keeps/(a, b) {
  vector<const int^/a>^/b out;
  bool operator()(self^, const int^/a x, const int^/a y) safe {
    mut self->out->push_back(x);
    return false;
  }
};
struct keeps_mutable/(a, b) {
  vector<int^/a>^/b out;
  bool operator()(self^, int^/a x) safe {
    mut self->out->push_back(x);
    return false;
  }
};
struct keeps_shared/(a, b) {
  vector<const int^/a>^/b out;
  bool operator()(self^, const int^/a x) safe {
    mut self->out->push_back(x);
    return false;
  }
};

int main() safe {
  vector<int> v { 2, 1 };
  vector<const int^> shared{};
  vector<int^> mutable_ones{};
  keeps f{^shared};
  keeps_mutable g{^mutable_ones};
  keeps_shared h{^shared};
  USE;
}
