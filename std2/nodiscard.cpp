// The std2 functions whose result says whether they did anything are
// [[nodiscard]]: every try_ and checked_ function, and empty(). A call that
// drops the result is a warning, since the code after it then goes on as if
// the call had succeeded, or `empty()` was written where `clear()` was meant.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using namespace std2;

void dropped() safe {
  vector<int> v = {1, 2};
  mut v.try_reserve(8);          // expected-warning {{ignoring return value of function declared with 'nodiscard' attribute}}
  mut v.try_push_back(3);        // expected-warning {{ignoring return value}}
  mut v.try_insert(0, 0);        // expected-warning {{ignoring return value}}
  mut v.try_remove(0);           // expected-warning {{ignoring return value}}
  mut v.try_swap(0, 1);          // expected-warning {{ignoring return value}}
  v.try_clone();                 // expected-warning {{ignoring return value}}
  v.empty();                     // expected-warning {{ignoring return value}}
  checked_subslice(v.slice(), 0, 1);  // expected-warning {{ignoring return value}}
  try_rotate(mut v.slice(), 1);  // expected-warning {{ignoring return value}}

  string s("text");
  mut s.try_append("more");      // expected-warning {{ignoring return value}}
  s.checked_substr(1);           // expected-warning {{ignoring return value}}
  s.str().checked_substr(1);     // expected-warning {{ignoring return value}}
  s.empty();                     // expected-warning {{ignoring return value}}
  s.str().empty();               // expected-warning {{ignoring return value}}
  try_to_string(5);              // expected-warning {{ignoring return value}}
  try_format("{}", 5);           // expected-warning {{ignoring return value}}

  map<int, int> m;
  mut m.try_insert(1, 2);        // expected-warning {{ignoring return value}}
  mut m.try_get_or_insert(1, 2); // expected-warning {{ignoring return value}}
  m.empty();                     // expected-warning {{ignoring return value}}
  unordered_set<int> u;
  mut u.try_insert(1);           // expected-warning {{ignoring return value}}
  mut u.try_reserve(8);          // expected-warning {{ignoring return value}}

  deque<int> d;
  mut d.try_push_front(1);       // expected-warning {{ignoring return value}}
  stack<int> st;
  mut st.try_push(1);            // expected-warning {{ignoring return value}}
  st.empty();                    // expected-warning {{ignoring return value}}

  box<int>::try_new(1);          // expected-warning {{ignoring return value}}
  rc<int>::try_new(1);           // expected-warning {{ignoring return value}}
  checked_add(1, 2);             // expected-warning {{ignoring return value}}
  checked_cast<short>(70000);    // expected-warning {{ignoring return value}}
  chrono::seconds(1).checked_add(chrono::seconds(1));  // expected-warning {{ignoring return value}}
  checked_sum(v.iter());         // expected-warning {{ignoring return value}}

  mutex<int> mtx(0);
  mtx.try_lock();                // expected-warning {{ignoring return value}}
  ref_cell<int> cell(0);
  cell.try_borrow();             // expected-warning {{ignoring return value}}
}

// Using the result, in any way, is not a warning.
void used() safe {
  vector<int> v = {1, 2};
  if (!mut v.try_reserve(8)) return;
  bool was_empty = v.empty();
  auto put = mut v.try_push_back(3);
  // A result that really isn't wanted is discarded by saying so.
  (void)mut v.try_swap(0, 1);
  (void)was_empty;
  (void)put.is_ok();
}
