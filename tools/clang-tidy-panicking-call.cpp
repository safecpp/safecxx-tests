// safecxx-panicking-call against std2 itself: each call that can panic is
// reported with the std2 function that reports the condition instead, and
// nothing else is. With the option AllocationFailure the functions that
// panic only when memory runs out are reported too.
// REQUIRES: safecxx, clang-tidy
// RUN: %clang_tidy -checks='-*,safecxx-panicking-call' %s -- -std=c++20 2>&1 \
// RUN:   | FileCheck %s --implicit-check-not='panics'
// RUN: %clang_tidy -checks='-*,safecxx-panicking-call' \
// RUN:   -config='{CheckOptions: {safecxx-panicking-call.AllocationFailure: true}}' \
// RUN:   %s -- -std=c++20 2>&1 \
// RUN:   | FileCheck %s --check-prefixes=CHECK,MEMORY --implicit-check-not='panics'

#feature on safety
#include <std2.h>

using namespace std2;

// A function of the program's own with a std2 name is not reported.
namespace mine {
int subslice(int x) safe { return x; }
struct vector {
  int front(const self^) safe { return 0; }
};
} // namespace mine

int positions(vector<int>^ v, deque<int>^ d) safe {
  int a = v[0];
  // CHECK: :[[@LINE-1]]:11: warning: 'vector::operator[]' panics if the position is out of bounds; 'get' or 'get_mut' reports it instead [safecxx-panicking-call]
  int b = *v.front();
  // CHECK: :[[@LINE-1]]:12: warning: 'vector::front' panics if the container is empty; 'first' or 'first_mut' reports it instead
  int c = *v.back();
  // CHECK: :[[@LINE-1]]:12: warning: 'vector::back' panics if the container is empty; 'last' or 'last_mut' reports it instead
  int removed = v.remove(0);
  // CHECK: :[[@LINE-1]]:17: warning: 'vector::remove' panics if the position is out of bounds; 'try_remove' reports it instead
  v.swap(0, 1);
  // CHECK: :[[@LINE-1]]:3: warning: 'vector::swap' panics if the position is out of bounds; 'try_swap' reports it instead
  int e = d[0];
  // CHECK: :[[@LINE-1]]:11: warning: 'deque::operator[]' panics if the position is out of bounds; 'get' or 'get_mut' reports it instead

  // The forms that report it are not flagged.
  bool some = v.get(0).is_some() && v.first().is_some() && d.get(0).is_some();
  bool swapped = v.try_swap(0, 1);
  int mine_too = mine::subslice(1) + mine::vector().front();
  return a + b + c + removed + e + some + swapped + mine_too;
}

void memory(vector<int>^ v, string^ s) safe {
  // A function that panics only when memory runs out is reported only with
  // the option AllocationFailure.
  v.push_back(1);
  // MEMORY: :[[@LINE-1]]:3: warning: 'vector::push_back' panics if memory runs out; 'try_push_back' reports it instead
  v.reserve(100);
  // MEMORY: :[[@LINE-1]]:3: warning: 'vector::reserve' panics if memory runs out; 'try_reserve' reports it instead
  s.append("text");
  // MEMORY: :[[@LINE-1]]:3: warning: 'basic_string::append' panics if memory runs out; 'try_append' reports it instead
  box<int> boxed(1);
  // MEMORY: :[[@LINE-1]]:12: warning: 'box::box' panics if memory runs out; 'try_new' or 'try_clone' reports it instead
  vector<int> copy = cpy *v;
  // MEMORY: :[[@LINE-1]]:22: warning: 'vector::vector' panics if memory runs out; 'try_clone' reports it instead
  rc<int> counted(1);
  // MEMORY: :[[@LINE-1]]:11: warning: 'rc::rc' panics if memory runs out; 'try_new' reports it instead

  // One that panics for another reason as well is always reported, and the
  // option adds the second reason.
  v.insert(0, 1);
  // CHECK: :[[@LINE-1]]:3: warning: 'vector::insert' panics if the position is out of bounds{{(, or if memory runs out)?}}; 'try_insert' reports it instead

  // Never reported: an empty container allocates nothing, a relocation
  // copies nothing, and another owner of an rc shares its allocation.
  vector<int> empty;
  vector<int> moved = rel copy;
  rc<int> shared = cpy counted;
}

int values(optional<int> o, expected<int, int> r, const map<int, int>^ m) safe {
  int a = o.or_panic();
  // CHECK: :[[@LINE-1]]:11: warning: 'optional::or_panic' panics if there is no value; 'match' or 'unwrap_or' reports it instead
  int b = r.or_panic();
  // CHECK: :[[@LINE-1]]:11: warning: 'expected::or_panic' panics if it holds an error; 'match' reports it instead
  int c = m[1];
  // CHECK: :[[@LINE-1]]:11: warning: 'map::operator[]' panics if the key is absent; 'get' reports it instead
  return a + b + c;
}

void others(string_view text, const [int; dyn]^ s, chrono::duration d,
            const ref_cell<int>^ cell) safe {
  string_view part = text.substr(1);
  // CHECK: :[[@LINE-1]]:22: warning: 'basic_string_view::substr' panics if the position is out of range or inside a character; 'checked_substr' reports it instead
  const [int; dyn]^ some = subslice(s, 0, 1);
  // CHECK: :[[@LINE-1]]:28: warning: 'subslice' panics if the position is out of bounds; 'checked_subslice' reports it instead
  chrono::duration twice = d + d;
  // CHECK: :[[@LINE-1]]:30: warning: 'duration::operator+' panics if the result is out of range; 'checked_add' reports it instead
  auto borrowed = cell.borrow();
  // CHECK: :[[@LINE-1]]:19: warning: 'ref_cell::borrow' panics if the value is already borrowed; 'try_borrow' reports it instead
  string made = format("{}", 1);
  // CHECK: :[[@LINE-1]]:17: warning: 'format' panics for a bad width from an argument{{(, or if memory runs out)?}}; 'try_format' reports it instead
  if (text.empty()) panic("no text");
  // CHECK: :[[@LINE-1]]:21: warning: 'panic' panics always; std2 has no form of it that doesn't
}
