// More forms that report running out of memory, and a bad position, where
// the plain forms panic: try_insert, try_insert_range, try_append_range,
// try_resize, try_split_off and try_clone on vector; try_insert on deque;
// try_insert, try_push, try_push_back, try_resize and try_clone on string;
// try_clone on box; try_insert on the three maps and the three sets;
// try_channel. The nothrow operator new is replaced here so that it fails on
// request, and the program must end normally.
//
// Every string is made before allocations are made to fail, and nothing
// here allocates while they do except the member under test.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#include <cstdlib>
#include <new>

static bool fail_allocations = false;

void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
  return fail_allocations ? nullptr : std::malloc(n);
}

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

void vectors() {
  vector<int> v = {1, 2, 3, 4};  // full: size and capacity 4
  vector<int> more = {7, 8};
  mut v.shrink_to_fit();
  assert(v.capacity() == 4);

  fail_allocations = true;
  assert((mut v.try_insert(1, 9)).err_or_panic() == 9);
  assert(!mut v.try_insert_range(1, more.slice()));
  assert(!mut v.try_append_range(more.slice()));
  assert(!mut v.try_resize(6, 0));
  assert(v.try_clone().is_none());
  assert((mut v.try_split_off(2)).is_none());
  assert(v.size() == 4 && v[0] == 1 && v[1] == 2 && v[2] == 3 && v[3] == 4);
  assert(v.capacity() == 4);
  // What needs no memory still works.
  assert(mut v.try_resize(3, 0) && v.size() == 3);
  assert((mut v.try_insert(0, 0)).is_ok());
  assert(mut v.try_append_range(subslice(more.slice(), 0, 0)));
  assert((mut v.try_split_off(4)).or_panic().empty());
  assert(v.size() == 4 && v[0] == 0 && v[1] == 1 && v[2] == 2 && v[3] == 3);

  fail_allocations = false;
  // A bad position is refused with memory to spare.
  assert(!mut v.try_insert_range(5, more.slice()));
  assert(mut v.try_insert_range(1, more.slice()));
  assert((v == vector<int>{0, 7, 8, 1, 2, 3}));
  assert(mut v.try_append_range(more.slice()));
  assert(mut v.try_resize(10, 5));
  assert(v.size() == 10 && v[7] == 8 && v[8] == 5 && v[9] == 5);
  vector<int> copy = v.try_clone().or_panic();
  assert(copy == v);
  vector<int> tail = (mut v.try_split_off(6)).or_panic();
  assert(v.size() == 6 && tail.size() == 4 && tail[0] == 7);
  assert((mut v.try_insert(6, 4)).is_ok() && v[6] == 4);
}

void deques() {
  deque<int> d;
  assert(mut d.try_reserve(2));
  mut d.push_back(1);
  mut d.push_back(3);
  fail_allocations = true;
  assert((mut d.try_insert(1, 2)).err_or_panic() == 2);
  assert(d.size() == 2 && d[0] == 1 && d[1] == 3);
  fail_allocations = false;
  assert((mut d.try_insert(1, 2)).is_ok());
  assert((mut d.try_insert(4, 9)).err_or_panic() == 9);  // a bad position
  assert(d.size() == 3 && d[0] == 1 && d[1] == 2 && d[2] == 3);
}

void strings() {
  string s("abcd");
  mut s.shrink_to_fit();
  assert(s.capacity() == 4);

  fail_allocations = true;
  assert(!mut s.try_insert(2, "xy"));
  assert(!mut s.try_push(U'e'));
  assert(!mut s.try_push_back('e'));
  assert(!mut s.try_resize(8, '-'));
  assert(s.try_clone().is_none());
  assert(s == "abcd" && s.capacity() == 4);
  // What needs no memory still works.
  assert(mut s.try_insert(2, ""));
  assert(mut s.try_resize(3) && s == "abc");
  assert(mut s.try_push_back('d') && s == "abcd");
  assert(string().try_clone().or_panic().empty());

  fail_allocations = false;
  // Bad positions and characters are refused with memory to spare.
  string accented("é");
  assert(!mut accented.try_insert(1, "x"));     // inside é
  assert(!mut accented.try_insert(3, "x"));     // past the end
  assert(!mut accented.try_resize(1));          // would split é
  assert(!mut accented.try_resize(4, '\xc3'));  // part of a longer character
  assert(!mut accented.try_push(0xD800));       // a surrogate
  assert(!mut accented.try_push(0x110000));     // past the last character
  assert(!mut accented.try_push_back('\xa9'));
  assert(accented == "é");

  assert(mut s.try_insert(2, "xy") && s == "abxycd");
  assert(mut s.try_push(U'é') && mut s.try_push(U'€') && mut s.try_push(0x1F600));
  assert(s.size() == 6 + 2 + 3 + 4);
  assert(mut s.try_resize(6) && mut s.try_resize(8, '-') && s == "abxycd--");
  assert(s.try_clone().or_panic() == s);
}

void boxes() {
  box<int> b(5);
  fail_allocations = true;
  assert(b.try_clone().is_none());
  fail_allocations = false;
  box<int> c = b.try_clone().or_panic();
  *mut c += 1;
  assert(*b == 5 && *c == 6);
}

// A map with 300 even keys: with no memory, odd keys go in while there is
// room and are handed back when there is none, and the map stays whole.
template<class Map>
void check_map() {
  Map m;
  fail_allocations = true;
  auto refused = mut m.try_insert(1, 10);
  assert(refused.is_err());
  auto back = (rel refused).err_or_panic();
  assert(back.key == 1 && back.value == 10 && m.size() == 0);

  fail_allocations = false;
  for (int k = 0; k < 600; k += 2)
    assert((mut m.try_insert(k, k)).or_panic().is_none());
  assert((mut m.try_insert(4, 40)).or_panic().or_panic() == 4);  // the old value

  fail_allocations = true;
  // Replacing a value needs no memory.
  assert((mut m.try_insert(4, 4)).or_panic().or_panic() == 40);
  std::size_t added = 0;
  std::size_t handed_back = 0;
  for (int k = 1; k < 600; k += 2) {
    auto r = mut m.try_insert(k, -k);
    if (r.is_ok()) {
      assert((rel r).or_panic().is_none());
      ++added;
    } else {
      auto e = (rel r).err_or_panic();
      assert(e.key == k && e.value == -k);
      ++handed_back;
    }
  }
  fail_allocations = false;

  assert(handed_back != 0 && added + handed_back == 300);
  assert(m.size() == 300 + added);
  std::size_t found = 0;
  for (int k = 0; k < 600; ++k) {
    if (k % 2 == 0) assert(*m.get(k).or_panic() == k);
    else if (m.contains_key(k)) { assert(*m.get(k).or_panic() == -k); ++found; }
  }
  assert(found == added);

  // With memory again, every key that was refused goes in.
  for (int k = 1; k < 600; k += 2)
    assert((mut m.try_insert(k, -k)).is_ok());
  assert(m.size() == 600);
  for (int k = 0; k < 600; ++k)
    assert(*m.get(k).or_panic() == (k % 2 == 0 ? k : -k));
}

template<class Set>
void check_set() {
  Set s;
  fail_allocations = true;
  assert((mut s.try_insert(1)).err_or_panic() == 1);
  assert(s.size() == 0);

  fail_allocations = false;
  for (int k = 0; k < 600; k += 2)
    assert((mut s.try_insert(k)).or_panic());
  assert(!(mut s.try_insert(4)).or_panic());  // already there

  fail_allocations = true;
  assert(!(mut s.try_insert(4)).or_panic());  // needs no memory
  std::size_t added = 0;
  std::size_t handed_back = 0;
  for (int k = 1; k < 600; k += 2) {
    auto r = mut s.try_insert(k);
    if (r.is_ok()) {
      assert((rel r).or_panic());
      ++added;
    } else {
      assert((rel r).err_or_panic() == k);
      ++handed_back;
    }
  }
  fail_allocations = false;

  assert(handed_back != 0 && added + handed_back == 300);
  assert(s.size() == 300 + added);
  std::size_t found = 0;
  for (int k = 0; k < 600; ++k) {
    if (k % 2 == 0) assert(s.contains(k));
    else if (s.contains(k)) ++found;
  }
  assert(found == added);

  for (int k = 1; k < 600; k += 2)
    assert((mut s.try_insert(k)).is_ok());
  assert(s.size() == 600);
}

void channels() {
  assert(try_channel<int>(0).is_none());  // refused with memory to spare
  fail_allocations = true;
  assert(try_channel<int>(4).is_none());
  fail_allocations = false;
  auto [tx, rx] = try_channel<int>(4).or_panic();
  assert(tx.try_send(7).is_ok());
  assert(rx.try_recv().or_panic() == 7);
}

int main() {
  vectors();
  deques();
  strings();
  boxes();
  check_map<map<int, int>>();
  check_map<flat_map<int, int>>();
  check_map<unordered_map<int, int>>();
  check_set<set<int>>();
  check_set<flat_set<int>>();
  check_set<unordered_set<int>>();
  channels();
}
