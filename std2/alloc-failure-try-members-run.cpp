// The members that still panicked when memory ran out, in the form that
// reports it and leaves the object as it was: try_with_capacity, try_append,
// try_extend and try_shrink_to_fit on vector; try_assign, try_replace,
// try_shrink_to_fit, try_to_upper and try_to_lower on string; try_resize,
// try_shrink_to_fit and try_clone on deque; try_push and try_clone on the
// adaptors; try_get_or_insert and try_clone on the maps; try_clone on the
// sets; try_reserve on the unordered containers; try_make_mut on rc and
// arc. The nothrow operator new is replaced here so that it fails on
// request, and the program must end normally.
//
// Every value is made before allocations are made to fail, and nothing
// here allocates while they do except the member under test.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#include <cstdlib>
#include <new>

static bool fail_allocations = false;

void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
  return fail_allocations ? nullptr : std::malloc(n ? n : 1);
}

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

void vectors() {
  assert(vector<int>::try_with_capacity(4).or_panic().capacity() >= 4);
  assert(vector<int>::try_with_capacity(std::size_t(-1)).is_none());

  vector<int> v = {1, 2};
  vector<int> other = {3, 4};
  mut v.shrink_to_fit();
  assert(v.capacity() == 2);

  fail_allocations = true;
  assert(vector<int>::try_with_capacity(4).is_none());
  assert(vector<int>::try_with_capacity(0).or_panic().empty());  // needs no memory
  auto refused = mut v.try_append(rel other);
  assert(refused.is_err());
  other = (rel refused).err_or_panic();  // the vector is back, whole
  assert(other.size() == 2 && other[0] == 3 && v.size() == 2);
  // The first item has nowhere to go, and comes back.
  assert((mut v.try_extend(views::iota(5, 9))).err_or_panic() == 5);
  assert(v.size() == 2 && v[1] == 2);
  fail_allocations = false;

  assert((mut v.try_append(rel other)).is_ok());
  assert(v.size() == 4 && v[2] == 3 && v[3] == 4);

  // Room for two more: they go in, and the third comes back.
  assert(mut v.try_reserve(6));
  mut v.shrink_to_fit();
  assert(mut v.try_reserve(6) && v.capacity() == 6);
  fail_allocations = true;
  assert((mut v.try_extend(views::iota(5, 9))).err_or_panic() == 7);
  assert(v.size() == 6 && v[4] == 5 && v[5] == 6);
  // An iterator that ends before the room does is taken whole.
  mut v.truncate(4);
  assert((mut v.try_extend(views::iota(5, 7))).is_ok() && v.size() == 6);
  // No smaller buffer to move to: the capacity stays.
  mut v.truncate(3);
  assert(!mut v.try_shrink_to_fit());
  assert(v.capacity() == 6 && v.size() == 3 && v[2] == 3);
  fail_allocations = false;

  assert((mut v.try_extend(views::iota(5, 9))).is_ok() && v.size() == 7);
  assert(mut v.try_shrink_to_fit() && v.capacity() == 7 && v[6] == 8);
  // An empty vector gives its buffer back without needing another.
  mut v.clear();
  fail_allocations = true;
  bool emptied = mut v.try_shrink_to_fit();
  fail_allocations = false;
  assert(emptied && v.capacity() == 0);
}

void strings() {
  string s("abcd");
  mut s.shrink_to_fit();
  assert(s.capacity() == 4);

  fail_allocations = true;
  assert(!mut s.try_assign("abcde"));         // longer than the capacity
  assert(!mut s.try_replace(1, 2, "XYZ"));    // would grow by one
  assert(s.try_to_upper().is_none() && s.try_to_lower().is_none());
  assert(s == "abcd" && s.capacity() == 4);
  // What fits needs no memory.
  assert(mut s.try_replace(1, 2, "X") && s == "aXd");
  assert(mut s.try_assign("wxyz") && s == "wxyz");
  assert(mut s.try_assign("w") && s == "w");
  assert(!mut s.try_shrink_to_fit() && s.capacity() == 4 && s == "w");
  fail_allocations = false;

  // Bad positions are refused with memory to spare.
  string accented("é!");
  assert(!mut accented.try_replace(4, 1, "x"));  // past the end
  assert(!mut accented.try_replace(1, 1, "x"));  // inside é
  assert(!mut accented.try_replace(0, 1, "x"));  // ends inside é
  assert(accented == "é!");
  assert(mut accented.try_replace(0, 2, "e") && accented == "e!");
  assert(mut accented.try_replace(2, 100, "?") && accented == "e!?");

  assert(mut s.try_shrink_to_fit() && s.capacity() == 1);
  assert(mut s.try_assign("Mixed Case 1") && s == "Mixed Case 1");
  assert(s.try_to_upper().or_panic() == "MIXED CASE 1");
  assert(s.try_to_lower().or_panic() == "mixed case 1");
  assert(s.try_to_upper().or_panic() == s.to_upper());
  assert(s.to_lower() == "mixed case 1" && s == "Mixed Case 1");
  assert(mut s.try_replace(0, 5, "Upper and lower") && s == "Upper and lower Case 1");
}

void deques() {
  deque<int> d;
  assert(mut d.try_reserve(2));
  mut d.push_back(1);
  mut d.push_back(2);

  fail_allocations = true;
  assert(!mut d.try_resize(5, 9));
  assert(d.try_clone().is_none());
  assert(d.size() == 2 && d[0] == 1 && d[1] == 2);
  assert(mut d.try_resize(1, 9) && d.size() == 1);   // shrinking needs no memory
  assert(mut d.try_resize(2, 7) && d[1] == 7);       // nor does what fits
  assert(mut d.try_shrink_to_fit());                 // already exact
  fail_allocations = false;

  assert(mut d.try_resize(5, 9) && d.size() == 5 && d[4] == 9);
  deque<int> copy = d.try_clone().or_panic();
  assert(copy == d);
  mut d.truncate(2);
  fail_allocations = true;
  bool shrunk = mut d.try_shrink_to_fit();
  fail_allocations = false;
  assert(!shrunk && d.capacity() >= 5 && d.size() == 2);
  assert(mut d.try_shrink_to_fit() && d.capacity() == 2 && d[1] == 7);
  assert(deque<int>().try_clone().or_panic().empty());
}

void adaptors() {
  stack<int> s;
  queue<int> q;
  priority_queue<int> h;
  fail_allocations = true;
  assert((mut s.try_push(1)).err_or_panic() == 1);
  assert((mut q.try_push(1)).err_or_panic() == 1);
  assert((mut h.try_push(1)).err_or_panic() == 1);
  assert(s.empty() && q.empty() && h.empty());
  fail_allocations = false;

  for (int i : views::iota(1, 4)) {
    assert((mut s.try_push(i)).is_ok());
    assert((mut q.try_push(i)).is_ok());
  }
  assert((mut h.try_push(3)).is_ok() && (mut h.try_push(9)).is_ok() && (mut h.try_push(5)).is_ok());
  assert(*s.top() == 3 && *q.front() == 1 && *h.top() == 9);
  assert((mut h.pop()).or_panic() == 9 && *h.top() == 5);

  fail_allocations = true;
  bool no_stack = s.try_clone().is_none();
  bool no_queue = q.try_clone().is_none();
  fail_allocations = false;
  assert(no_stack && no_queue);
  stack<int> s2 = s.try_clone().or_panic();
  queue<int> q2 = q.try_clone().or_panic();
  mut s2.pop();
  mut q2.pop();
  assert(*s2.top() == 2 && *s.top() == 3);     // the copies are their own
  assert(*q2.front() == 2 && *q.front() == 1);
}

template<class Map>
void check_map() {
  Map m;
  fail_allocations = true;
  auto refused = mut m.try_get_or_insert(1, 10);
  assert(refused.is_err());
  auto back = (rel refused).err_or_panic();
  assert(back.key == 1 && back.value == 10 && m.size() == 0);
  fail_allocations = false;

  *(mut m.try_get_or_insert(1, 10)).or_panic() += 1;
  assert(m.size() == 1 && m[1] == 11);
  for (int k = 2; k < 200; ++k)
    assert(*(mut m.try_get_or_insert(k, k)).or_panic() == k);

  fail_allocations = true;
  // A key that is there needs no memory: its value comes back, not 99.
  bool kept = *(mut m.try_get_or_insert(1, 99)).or_panic() == 11;
  bool no_copy = m.try_clone().is_none();
  fail_allocations = false;
  assert(kept && no_copy && m.size() == 199);

  Map copy = m.try_clone().or_panic();
  assert(copy == m);
  *(mut copy.try_get_or_insert(1, 0)).or_panic() = 0;
  assert(m[1] == 11 && copy[1] == 0);  // the copy is its own
  assert(Map().try_clone().or_panic().empty());
}

template<class Set>
void check_set() {
  Set s;
  for (int k = 0; k < 200; ++k) mut s.insert(k);
  fail_allocations = true;
  bool no_copy = s.try_clone().is_none();
  fail_allocations = false;
  assert(no_copy && s.size() == 200);

  Set copy = s.try_clone().or_panic();
  assert(copy.size() == 200);
  for (int k = 0; k < 200; ++k) assert(copy.contains(k));
  mut copy.remove(7);
  assert(s.contains(7) && !copy.contains(7));  // the copy is its own
  assert(Set().try_clone().or_panic().empty());
}

void unordered_reserve() {
  unordered_map<int, int> m;
  unordered_set<int> s;
  fail_allocations = true;
  bool no_map = !mut m.try_reserve(64);
  bool no_set = !mut s.try_reserve(64);
  fail_allocations = false;
  assert(no_map && no_set && m.bucket_count() == 0);

  mut m.insert(1, 10);
  mut s.insert(1);
  assert(mut m.try_reserve(64) && m.bucket_count() >= 64 && m[1] == 10);
  assert(mut s.try_reserve(64) && s.contains(1));
  assert(mut m.try_reserve(8));  // already that many
}

void shared_pointers() {
  // The only owner: nothing is allocated, so this can't fail.
  rc<int> only(1);
  fail_allocations = true;
  bool wrote = mut only.try_make_mut().is_some();
  fail_allocations = false;
  assert(wrote);

  // Shared: a copy is needed.
  rc<int> a(5);
  rc<int> b = cpy a;
  fail_allocations = true;
  bool refused = mut a.try_make_mut().is_none();
  fail_allocations = false;
  assert(refused && a.strong_count() == 2 && *a == 5 && *b == 5);
  *(mut a.try_make_mut()).or_panic() = 6;
  assert(*a == 6 && *b == 5 && a.strong_count() == 1 && b.strong_count() == 1);

  // Only a weak reference: the value moves to an allocation of its own.
  auto w = b.downgrade();
  fail_allocations = true;
  bool refused_weak = mut b.try_make_mut().is_none();
  fail_allocations = false;
  assert(refused_weak && w.upgrade().is_some() && *b == 5);
  *(mut b.try_make_mut()).or_panic() = 7;
  assert(*b == 7 && w.upgrade().is_none());

  arc<int> x(5);
  arc<int> y = cpy x;
  fail_allocations = true;
  bool arc_refused = mut x.try_make_mut().is_none();
  fail_allocations = false;
  assert(arc_refused && x.strong_count() == 2 && *x == 5);
  *(mut x.try_make_mut()).or_panic() = 6;
  assert(*x == 6 && *y == 5);

  auto yw = y.downgrade();
  fail_allocations = true;
  bool arc_refused_weak = mut y.try_make_mut().is_none();
  fail_allocations = false;
  // Refused, and y is still an arc that others can upgrade to.
  assert(arc_refused_weak && y.strong_count() == 1 && yw.upgrade().is_some() && *y == 5);
  *(mut y.try_make_mut()).or_panic() = 8;
  assert(*y == 8 && yw.upgrade().is_none());
}

int main() {
  vectors();
  strings();
  deques();
  adaptors();
  check_map<map<int, int>>();
  check_map<flat_map<int, int>>();
  check_map<unordered_map<int, int>>();
  check_set<set<int>>();
  check_set<flat_set<int>>();
  check_set<unordered_set<int>>();
  unordered_reserve();
  shared_pointers();
}
