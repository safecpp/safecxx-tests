// The forms of the index-taking mutators and of the slice functions that
// report a bad position instead of panicking: try_insert, try_remove,
// try_swap_remove, try_swap, try_erase and try_split_off on vector;
// try_insert, try_remove and try_swap on deque; checked_subslice,
// checked_split_at, try_rotate, try_copy, try_swap_ranges, try_partial_sort
// and try_nth_element on slices. Each is called where it succeeds and where
// the form without the prefix panics; in the second case the container must
// be left as it was, and the program must end normally.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// The caller's side of each result type, handled with a match.
string inserted_or_back(expected<(), string> r) safe {
  return match (r) {
    .ok(_)  => string("inserted");
    .err(t) => rel t;
  };
}

string removed_or(optional<string> o, string_view otherwise) safe {
  return match (o) {
    .some(s) => rel s;
    .none    => string(otherwise);
  };
}

std::size_t length_or(optional<const [int; dyn]^> o, std::size_t otherwise) safe {
  return match (o) {
    .some(s) => (*s)~length;
    .none    => otherwise;
  };
}

vector<string> letters() safe {
  vector<string> v;
  mut v.push_back(string("a"));
  mut v.push_back(string("b"));
  mut v.push_back(string("c"));
  return rel v;
}

bool is_abc(const vector<string>^ v) safe {
  return v.size() == 3 && v[0] == "a" && v[1] == "b" && v[2] == "c";
}

void vector_mutators() safe {
  vector<string> v = letters();

  // Out of bounds: nothing changes, and try_insert hands the value back.
  assert(inserted_or_back(mut v.try_insert(4, string("z"))) == "z");
  assert(removed_or(mut v.try_remove(3), "none") == "none");
  assert(removed_or(mut v.try_swap_remove(3), "none") == "none");
  assert(!mut v.try_swap(0, 3) && !mut v.try_swap(3, 0));
  assert(!mut v.try_erase(2, 4) && !mut v.try_erase(2, 1));
  assert((mut v.try_split_off(4)).is_none());
  assert(is_abc(v));

  // In bounds, at the edges too.
  assert(inserted_or_back(mut v.try_insert(3, string("d"))) == "inserted");  // at the end
  assert(inserted_or_back(mut v.try_insert(0, string("_"))) == "inserted");
  assert(v.size() == 5 && v[0] == "_" && v[4] == "d");
  assert(removed_or(mut v.try_remove(0), "none") == "_");
  assert(removed_or(mut v.try_swap_remove(0), "none") == "a");  // d moves to the front
  assert(v.size() == 3 && v[0] == "d" && v[1] == "b" && v[2] == "c");
  assert(mut v.try_swap(0, 2) && mut v.try_swap(1, 1));
  assert(v[0] == "c" && v[2] == "d");
  assert(mut v.try_erase(1, 1) && v.size() == 3);  // an empty range is fine
  assert(mut v.try_erase(0, 2));
  assert(v.size() == 1 && v[0] == "d");
  vector<string> tail = (mut v.try_split_off(0)).or_panic();
  assert(v.empty() && tail.size() == 1 && tail[0] == "d");
  assert((mut v.try_split_off(0)).or_panic().empty());  // the end of an empty vector

  // An empty vector has no element to remove or exchange, but a position 0
  // to insert at.
  assert(removed_or(mut v.try_remove(0), "none") == "none");
  assert(!mut v.try_swap(0, 0));
  assert(inserted_or_back(mut v.try_insert(0, string("x"))) == "inserted");
  assert(v.size() == 1);
}

void deque_mutators() safe {
  deque<string> d;
  // Elements on both sides of the end of the ring's memory.
  mut d.push_back(string("b"));
  mut d.push_back(string("c"));
  mut d.push_front(string("a"));

  assert(inserted_or_back(mut d.try_insert(4, string("z"))) == "z");
  assert(removed_or(mut d.try_remove(3), "none") == "none");
  assert(!mut d.try_swap(0, 3) && !mut d.try_swap(3, 0));
  assert(d.size() == 3 && d[0] == "a" && d[1] == "b" && d[2] == "c");

  assert(inserted_or_back(mut d.try_insert(3, string("d"))) == "inserted");
  assert(inserted_or_back(mut d.try_insert(1, string("-"))) == "inserted");
  assert(d.size() == 5 && d[1] == "-" && d[4] == "d");
  assert(removed_or(mut d.try_remove(1), "none") == "-");
  assert(removed_or(mut d.try_remove(3), "none") == "d");
  assert(mut d.try_swap(0, 2));
  assert(d.size() == 3 && d[0] == "c" && d[1] == "b" && d[2] == "a");

  deque<string> none;
  assert(removed_or(mut none.try_remove(0), "none") == "none");
  assert(!mut none.try_swap(0, 0));
  assert(inserted_or_back(mut none.try_insert(1, string("y"))) == "y");
  assert(none.empty());
}

void slice_views() safe {
  vector<int> v = {0, 1, 2, 3, 4};
  assert(length_or(checked_subslice(v.slice(), 1, 4), 99) == 3);
  assert(length_or(checked_subslice(v.slice(), 5, 5), 99) == 0);  // empty, at the end
  assert(length_or(checked_subslice(v.slice(), 0, 6), 99) == 99);
  assert(length_or(checked_subslice(v.slice(), 3, 2), 99) == 99);
  assert(length_or(checked_subslice(v.slice(), 6, 6), 99) == 99);

  // A mutable part can be written through.
  match (checked_subslice(mut v.slice(), 3, 5)) {
    .some(part) => fill(part, 9);
    .none       => panic("the range is in bounds");
  };
  assert((v == vector<int>{0, 1, 2, 9, 9}));

  // Arrays, shared and mutable.
  [int; 4] a = {1, 2, 3, 4};
  assert(length_or(checked_subslice(^const a, 1, 3), 99) == 2);
  assert(length_or(checked_subslice(^const a, 1, 5), 99) == 99);
  assert(checked_subslice(^a, 2, 5).is_none());
  checked_subslice(^a, 0, 2).or_panic()[0] = 7;
  assert(a[0] == 7);

  assert(checked_split_at(v.slice(), 6).is_none());
  assert(checked_split_at(mut v.slice(), 6).is_none());
  auto ends = checked_split_at(v.slice(), 5).or_panic();
  assert((*ends.first)~length == 5 && (*ends.second)~length == 0);
  auto [low, high] = checked_split_at(mut v.slice(), 2).or_panic();
  low[0] = high[0];  // both halves in use at once
  high[0] = 5;
  assert((v == vector<int>{2, 1, 5, 9, 9}));
}

void slice_algorithms() safe {
  vector<int> v = {5, 3, 1, 4, 2};
  vector<int> same = cpy v;
  auto greater = [](const int^ a, const int^ b) safe { return *a > *b; };

  // Where the plain function panics, nothing moves.
  assert(!try_rotate(mut v.slice(), 6));
  assert(!try_partial_sort(mut v.slice(), 6));
  assert(!try_partial_sort(mut v.slice(), 6, greater));
  assert(!try_nth_element(mut v.slice(), 5));
  assert(!try_nth_element(mut v.slice(), 5, greater));
  assert(v == same);

  assert(try_rotate(mut v.slice(), 5));  // a whole turn changes nothing
  assert(v == same);
  assert(try_rotate(mut v.slice(), 2));
  assert((v == vector<int>{1, 4, 2, 5, 3}));
  assert(try_partial_sort(mut v.slice(), 2));
  assert(v[0] == 1 && v[1] == 2);
  assert(try_partial_sort(mut v.slice(), 2, greater));
  assert(v[0] == 5 && v[1] == 4);
  assert(try_nth_element(mut v.slice(), 2));
  assert(v[2] == 3);
  assert(try_nth_element(mut v.slice(), 0, greater));
  assert(v[0] == 5);
  assert(try_partial_sort(mut v.slice(), 0));  // nothing to put first

  vector<int> none;
  assert(!try_nth_element(mut none.slice(), 0));
  assert(try_rotate(mut none.slice(), 0) && try_partial_sort(mut none.slice(), 0));

  // Slices of different lengths are left alone.
  vector<string> two = {string("a"), string("b")};
  vector<string> three = {string("x"), string("y"), string("z")};
  assert(!try_copy(two.slice(), mut three.slice()));
  assert(!try_swap_ranges(mut two.slice(), mut three.slice()));
  assert(two[0] == "a" && three[0] == "x" && three[2] == "z");

  assert(try_swap_ranges(mut two.slice(), subslice(mut three.slice(), 1, 3)));
  assert(two[0] == "y" && two[1] == "z" && three[1] == "a" && three[2] == "b");
  assert(try_copy(two.slice(), subslice(mut three.slice(), 0, 2)));
  assert(three[0] == "y" && three[1] == "z" && three[2] == "b");
  assert(try_copy(subslice(two.slice(), 0, 0), subslice(mut three.slice(), 3, 3)));
}

int main() {
  vector_mutators();
  deque_mutators();
  slice_views();
  slice_algorithms();
}
