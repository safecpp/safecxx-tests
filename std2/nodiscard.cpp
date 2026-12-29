// The std2 functions whose result says whether they did anything are
// [[nodiscard]]: every try_ and checked_ function, and empty(). A call that
// drops the result is a warning, since the code after it then goes on as if
// the call had succeeded, or `empty()` was written where `clear()` was meant.
// So are the type expected, file::flush, the functions that return a lock
// guard or a cell's borrow, and the string functions that return new text.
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

// An expected is [[nodiscard]] as a type, so that an error can't be dropped
// by accident whatever function returned it.
expected<int, int> may_fail() safe;

void dropped_errors(file^ out, string_view path) safe {
  may_fail();                    // expected-warning {{ignoring return value of type 'expected<int, int>' declared with 'nodiscard' attribute}}
  mut out.write_text("text");    // expected-warning {{ignoring return value}}
  file::open(path, "r");         // expected-warning {{ignoring return value}}
  mut out.flush();               // expected-warning {{ignoring return value}}
  read_line();                   // expected-warning {{ignoring return value}}
}

// A guard that is dropped at once guards nothing.
void dropped_guards(const mutex<int>^ m, const shared_mutex<int>^ sm,
                    const ref_cell<int>^ cell) safe {
  m.lock();                      // expected-warning {{ignoring return value}}
  sm.lock();                     // expected-warning {{ignoring return value}}
  sm.lock_shared();              // expected-warning {{ignoring return value}}
  cell.borrow();                 // expected-warning {{ignoring return value}}
  cell.borrow_mut();             // expected-warning {{ignoring return value}}
}

// These return new text; none of them changes the string it is called on.
void dropped_text(string s) safe {
  s.to_upper();                  // expected-warning {{ignoring return value}}
  s.to_lower();                  // expected-warning {{ignoring return value}}
  s.trim();                      // expected-warning {{ignoring return value}}
  s.trim_start();                // expected-warning {{ignoring return value}}
  s.trim_end();                  // expected-warning {{ignoring return value}}
  s.substr(1);                   // expected-warning {{ignoring return value}}
  s.replace_all("a", "b");       // expected-warning {{ignoring return value}}
  s.str().trim();                // expected-warning {{ignoring return value}}
  s.str().substr(1);             // expected-warning {{ignoring return value}}
  s.str().replace_all("a", "b"); // expected-warning {{ignoring return value}}
}

// An optional is not: dropping what pop_back or insert returns is ordinary.
void optional_is_not(vector<int>^ v, map<int, int>^ m) safe {
  mut v.pop_back();
  mut m.insert(1, 2);
  mut m.remove(1);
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
