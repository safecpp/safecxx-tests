// The examples of spec/std2-guide/slice.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: slice setup
int sum(const [int; dyn]^ s) safe {
  int total = 0;
  for (const int^ x : s)
    total += *x;
  return total;
}

// example: slice
void slice_type() safe {
  vector<int> v = {1, 2, 3};
  [int; 2] a = {4, 5};
  assert(sum(v.slice()) == 6);
  assert(sum(a) == 9);  // an array converts to a slice
}

// example: operator[]
void subscript() safe {
  [int; 3] a = {1, 2, 3};
  [int; dyn]^ s = ^a;
  s[0] = 10;
  assert(s[0] == 10 && s[2] == 3);
}

// example: operator[] unchecked
void unchecked_subscript() safe {
  [int; 3] a = {1, 2, 3};
  const [int; dyn]^ s = a;
  int total = 0;
  for (std::size_t i = 0; i < (*s)~length; ++i)
    total += s[i; unsafe];  // i is in bounds
  assert(total == 6);
}

// example: ~length
void slice_length() safe {
  vector<int> v = {1, 2, 3};
  const [int; dyn]^ s = v.slice();
  assert((*s)~length == 3);
}

// example: ~as_pointer
void slice_pointer() safe {
  vector<int> v = {1, 2, 3};
  const [int; dyn]^ s = v.slice();
  const int* p = (*s)~as_pointer;
  unsafe { assert(p[2] == 3); }
}

// example: slice_from_raw_parts
void from_raw_parts() safe {
  vector<int> v = {1, 2, 3};
  const int* p = v.data();
  unsafe { const [int; dyn]^ s = slice_from_raw_parts(p, 2); }
  assert((*s)~length == 2 && s[1] == 2);
}

// example: subslice
void subslice_example() safe {
  vector<int> v = {0, 1, 2, 3, 4};
  const [int; dyn]^ middle = subslice(v.slice(), 1, 4);
  assert((*middle)~length == 3 && middle[0] == 1);
  sort(subslice(mut v.slice(), 0, 2), [](const int^ a, const int^ b) safe {
    return *a > *b;
  });
  assert((v == vector<int>{1, 0, 2, 3, 4}));
}

// example: checked_subslice
void checked_subslice_example() safe {
  vector<int> v = {0, 1, 2, 3, 4};
  assert(checked_subslice(v.slice(), 1, 9).is_none());  // past the end
  assert(checked_subslice(v.slice(), 3, 1).is_none());  // reversed
  const [int; dyn]^ middle = checked_subslice(v.slice(), 1, 4).or_panic();
  assert((*middle)~length == 3 && middle[0] == 1);
}

// example: checked_split_at
void checked_split_at_example() safe {
  vector<int> v = {1, 2, 3, 4};
  assert(checked_split_at(v.slice(), 5).is_none());
  auto [low, high] = checked_split_at(mut v.slice(), 2).or_panic();
  low[0] = high[1];
  assert(v[0] == 4);
}

// example: split_at
void split_at_example() safe {
  vector<int> v = {1, 2, 3, 4};
  auto [low, high] = split_at(mut v.slice(), 2);
  low[0] = high[1];  // both halves are in use at once
  high[1] = 9;
  assert((v == vector<int>{4, 2, 3, 9}));
}

// example: get
void get_example() safe {
  vector<int> v = {10, 20};
  assert(*get(v.slice(), 1).or_panic() == 20);
  assert(get(v.slice(), 2).is_none());
}

// example: first
void first_example() safe {
  vector<int> v = {10, 20};
  assert(*first(v.slice()).or_panic() == 10);
  vector<int> none;
  assert(first(none.slice()).is_none());
}

// example: last
void last_example() safe {
  vector<int> v = {10, 20};
  *last(mut v.slice()).or_panic() = 21;
  assert(v[1] == 21);
}

// example: chunks
void chunks_example() safe {
  vector<int> v = {1, 2, 3, 4, 5};
  vector<int> sums;
  for (const [int; dyn]^ c : chunks(v.slice(), 2))
    mut sums.push_back(sum(c));
  assert((sums == vector<int>{3, 7, 5}));  // the last chunk has one element
}

// example: windows
void windows_example() safe {
  vector<int> v = {1, 4, 9, 16};
  vector<int> steps;
  for (const [int; dyn]^ w : windows(v.slice(), 2))
    mut steps.push_back(w[1] - w[0]);
  assert((steps == vector<int>{3, 5, 7}));
}

// example: split
void split_example() safe {
  vector<int> v = {1, 2, 0, 3};
  vector<int> sums;
  auto is_zero = [](const int^ x) safe { return *x == 0; };
  for (const [int; dyn]^ piece : split(v.slice(), is_zero))
    mut sums.push_back(sum(piece));
  assert((sums == vector<int>{3, 3}));
}

// example: to_array
void to_array_example() safe {
  vector<int> v = {1, 2, 3};
  [int; 3] a = to_array<3>(v.slice()).or_panic();
  assert(a[2] == 3);
  assert(to_array<2>(v.slice()).is_none());
}

// example: iter
void iter_slice() safe {
  vector<int> v = {1, 2, 3};
  [int; dyn]^ s = mut v.slice();
  for (int^ x : s)
    *x *= 10;
  assert((v == vector<int>{10, 20, 30}));
}

// example: iter of an array
void iter_array() safe {
  [string; 2] names = {string("Ada"), string("Grace")};
  for (string^ name : ^names)
    mut name->append("!");
  string all;
  for (string name : rel names)  // takes the strings out of the array
    mut all.append(name);
  assert(all == "Ada!Grace!");
}

// example: slice_iterator
void make_slice_iterator() safe {
  vector<int> v = {1, 2};
  slice_iterator<const int> it(v.slice());
  slice_iterator<const int> copy = it;
  assert(*(mut it.next()).or_panic() == 1);
  assert(*(mut copy.next()).or_panic() == 1);
}

// example: slice_iterator from pointers
void slice_iterator_from_pointers() safe {
  vector<int> v = {1, 2, 3};
  const int* p = v.data();
  unsafe { slice_iterator<const int> it(p, p + 2); }
  assert(count(it) == 2);
}

// example: slice_iterator::next
void slice_iterator_next() safe {
  vector<int> v = {1, 2};
  auto it = v.iter();
  assert(*(mut it.next()).or_panic() == 1);
  assert(*(mut it.next()).or_panic() == 2);
  assert((mut it.next()).is_none());
}

// example: slice_iterator::next_back
void slice_iterator_next_back() safe {
  vector<int> v = {1, 2, 3};
  auto it = v.iter();
  assert(*(mut it.next_back()).or_panic() == 3);
  assert(*(mut it.next()).or_panic() == 1);
}

// example: slice_iterator::take_rest
void slice_iterator_take_rest() safe {
  vector<int> v = {1, 2, 3};
  auto it = mut v.iter();
  *(mut it.next()).or_panic() = 10;
  for (int^ x : mut it.take_rest())
    *x = 0;
  assert((mut it.next()).is_none());
  assert((v == vector<int>{10, 0, 0}));
}

// example: chunks_iterator
void make_chunks_iterator() safe {
  vector<int> v = {1, 2, 3};
  chunks_iterator<const int> it(v.slice(), 2);
  assert(sum((mut it.next()).or_panic()) == 3);
}

// example: chunks_iterator::next
void chunks_iterator_next() safe {
  vector<int> v = {1, 2, 3};
  auto it = chunks(v.slice(), 2);
  assert(sum((mut it.next()).or_panic()) == 3);
  assert(sum((mut it.next()).or_panic()) == 3);
  assert((mut it.next()).is_none());
}

// example: chunks_iterator::next_back
void chunks_iterator_next_back() safe {
  vector<int> v = {1, 2, 3};
  auto it = chunks(v.slice(), 2);
  const [int; dyn]^ last_chunk = (mut it.next_back()).or_panic();
  assert((*last_chunk)~length == 1 && last_chunk[0] == 3);
}

// example: chunks_iterator::take_rest
void chunks_iterator_take_rest() safe {
  vector<int> v = {1, 2, 3, 4};
  auto it = chunks(mut v.slice(), 2);
  [int; dyn]^ head = (mut it.next()).or_panic();
  for ([int; dyn]^ c : mut it.take_rest())
    fill(c, 0);
  head[0] = 9;
  assert((v == vector<int>{9, 2, 0, 0}));
}

// example: windows_iterator
void make_windows_iterator() safe {
  vector<int> v = {1, 2, 3};
  windows_iterator<int> it(v.slice(), 2);
  assert(count(it) == 2);
}

// example: windows_iterator::next
void windows_iterator_next() safe {
  vector<int> v = {1, 2, 3};
  auto it = windows(v.slice(), 2);
  assert(sum((mut it.next()).or_panic()) == 3);
  assert(sum((mut it.next()).or_panic()) == 5);
  assert((mut it.next()).is_none());
}

// example: windows_iterator::next_back
void windows_iterator_next_back() safe {
  vector<int> v = {1, 2, 3};
  auto it = windows(v.slice(), 2);
  assert(sum((mut it.next_back()).or_panic()) == 5);
}

// example: split_iterator
void make_split_iterator() safe {
  vector<int> v = {1, 0, 2};
  auto is_zero = [](const int^ x) safe { return *x == 0; };
  split_iterator<const int, decltype(is_zero)> it(v.slice(), is_zero);
  std::size_t pieces = count(rel it);
  assert(pieces == 2);
}

// example: split_iterator::next
void split_iterator_next() safe {
  vector<int> v = {1, 2, 0, 4};
  auto it = split(v.slice(), [](const int^ x) safe { return *x == 0; });
  assert(sum((mut it.next()).or_panic()) == 3);
  assert(sum((mut it.next()).or_panic()) == 4);
  assert((mut it.next()).is_none());
}

// example: array_into_iterator
void make_array_into_iterator() safe {
  [string; 2] names = {string("Ada"), string("Grace")};
  array_into_iterator<string, 2> it(rel names);
  string first_name = (mut it.next()).or_panic();
  assert(first_name == "Ada");  // it drops "Grace"
}

// example: array_into_iterator::next
void array_into_iterator_next() safe {
  array_into_iterator<int, 2> it([int; 2]{1, 2});
  assert((mut it.next()).or_panic() == 1);
  assert((mut it.next()).or_panic() == 2);
  assert((mut it.next()).is_none());
}

// example: sort
void sort_example() safe {
  vector<int> v = {3, 1, 2};
  sort(mut v.slice());
  assert((v == vector<int>{1, 2, 3}));
  sort(mut v.slice(), [](const int^ a, const int^ b) safe { return *a > *b; });
  assert((v == vector<int>{3, 2, 1}));
}

// example: stable_sort
void stable_sort_example() safe {
  vector<int> v = {21, 10, 20, 11};
  // Compares the tens only.
  stable_sort(mut v.slice(), [](const int^ a, const int^ b) safe {
    return *a / 10 < *b / 10;
  });
  assert((v == vector<int>{10, 11, 21, 20}));
}

// example: sort_by_key setup
struct person {
  string name;
  int age;
};

// example: sort_by_key
void sort_by_key_example() safe {
  vector<person> v;
  mut v.push_back(person{string("Grace"), 45});
  mut v.push_back(person{string("Ada"), 36});
  sort_by_key(mut v.slice(), [](const person^ p) safe { return p->age; });
  assert(v[0].name == "Ada");
}

// example: stable_sort_by_key
void stable_sort_by_key_example() safe {
  vector<int> v = {21, 10, 20, 11};
  stable_sort_by_key(mut v.slice(), [](const int^ x) safe { return *x / 10; });
  assert((v == vector<int>{10, 11, 21, 20}));
}

// example: partial_sort
void partial_sort_example() safe {
  vector<int> v = {5, 3, 1, 4, 2};
  partial_sort(mut v.slice(), 2);
  assert(v[0] == 1 && v[1] == 2);
}

// example: nth_element
void nth_element_example() safe {
  vector<int> v = {5, 3, 1, 4, 2};
  nth_element(mut v.slice(), 2);
  assert(v[2] == 3);  // the median
}

// example: try_partial_sort
void try_partial_sort_example() safe {
  vector<int> v = {5, 3, 1, 4, 2};
  assert(!try_partial_sort(mut v.slice(), 6));  // only 5 elements
  assert(!try_nth_element(mut v.slice(), 5));
  assert((v == vector<int>{5, 3, 1, 4, 2}));    // unchanged
  assert(try_partial_sort(mut v.slice(), 2));
  assert(v[0] == 1 && v[1] == 2);
  assert(try_nth_element(mut v.slice(), 2));
  assert(v[2] == 3);
}

// example: is_sorted
void is_sorted_example() safe {
  vector<int> v = {1, 2, 2};
  assert(is_sorted(v.slice()));
  assert(!is_sorted(v.slice(), [](const int^ a, const int^ b) safe {
    return *a > *b;
  }));
}

// example: merge
void merge_example() safe {
  vector<int> a = {1, 3};
  vector<int> b = {2, 3, 4};
  assert((merge(a.slice(), b.slice()) == vector<int>{1, 2, 3, 3, 4}));
}

// example: reverse
void reverse_example() safe {
  vector<int> v = {1, 2, 3};
  reverse(mut v.slice());
  assert((v == vector<int>{3, 2, 1}));
}

// example: rotate
void rotate_example() safe {
  vector<int> v = {1, 2, 3, 4};
  rotate(mut v.slice(), 1);
  assert((v == vector<int>{2, 3, 4, 1}));
}

// example: try_rotate
void try_rotate_example() safe {
  vector<int> v = {1, 2, 3, 4};
  assert(!try_rotate(mut v.slice(), 5));
  assert((v == vector<int>{1, 2, 3, 4}));  // unchanged
  assert(try_rotate(mut v.slice(), 1));
  assert((v == vector<int>{2, 3, 4, 1}));
}

// example: partition
void partition_example() safe {
  vector<int> v = {1, 2, 3, 4};
  auto even = [](const int^ x) safe { return *x % 2 == 0; };
  std::size_t n = partition(mut v.slice(), even);
  assert(n == 2);
  assert(v[0] % 2 == 0 && v[1] % 2 == 0);
}

// example: stable_partition
void stable_partition_example() safe {
  vector<int> v = {1, 2, 3, 4};
  auto even = [](const int^ x) safe { return *x % 2 == 0; };
  std::size_t n = stable_partition(mut v.slice(), even);
  assert(n == 2);
  assert((v == vector<int>{2, 4, 1, 3}));
}

// example: swap_ranges
void swap_ranges_example() safe {
  vector<int> a = {1, 2};
  vector<int> b = {3, 4};
  swap_ranges(mut a.slice(), mut b.slice());
  assert((a == vector<int>{3, 4}) && (b == vector<int>{1, 2}));
}

// example: try_swap_ranges
void try_swap_ranges_example() safe {
  vector<int> a = {1, 2};
  vector<int> b = {3, 4};
  vector<int> longer = {5, 6, 7};
  assert(!try_swap_ranges(mut a.slice(), mut longer.slice()));
  assert((a == vector<int>{1, 2}));  // unchanged
  assert(try_swap_ranges(mut a.slice(), mut b.slice()));
  assert((a == vector<int>{3, 4}) && (b == vector<int>{1, 2}));
}

// example: shuffle
void shuffle_example() safe {
  vector<int> v = {1, 2, 3};
  random_engine random(1);  // a fixed seed gives the same order every time
  shuffle(mut v.slice(), ^random);
  sort(mut v.slice());
  assert((v == vector<int>{1, 2, 3}));  // the same elements
}

// example: fill
void fill_example() safe {
  vector<int> v = {1, 2, 3};
  fill(mut v.slice(), 7);
  assert((v == vector<int>{7, 7, 7}));
}

// example: copy
void copy_example() safe {
  vector<int> from = {1, 2};
  vector<int> to = {0, 0, 0};
  copy(from.slice(), subslice(mut to.slice(), 1, 3));
  assert((to == vector<int>{0, 1, 2}));
}

// example: try_copy
void try_copy_example() safe {
  vector<int> from = {1, 2};
  vector<int> to = {0, 0, 0};
  assert(!try_copy(from.slice(), mut to.slice()));  // 2 elements into 3
  assert((to == vector<int>{0, 0, 0}));             // unchanged
  assert(try_copy(from.slice(), subslice(mut to.slice(), 1, 3)));
  assert((to == vector<int>{0, 1, 2}));
}

// example: contains
void contains_example() safe {
  vector<int> v = {1, 2, 3};
  assert(contains(v.slice(), 2));
  assert(!contains(subslice(v.slice(), 0, 1), 2));
}

// example: find
void find_example() safe {
  vector<int> v = {5, 6, 6};
  assert(find(v.slice(), 6).or_panic() == 1);
  assert(find(v.slice(), 7).is_none());
}

// example: search
void search_example() safe {
  vector<int> v = {1, 2, 3, 4};
  vector<int> part = {2, 3};
  assert(search(v.slice(), part.slice()).or_panic() == 1);
}

// example: equal_elements
void equal_elements_example() safe {
  vector<int> v = {1, 2, 1, 2};
  auto [low, high] = split_at(v.slice(), 2);
  assert(equal_elements(low, high));
}

// example: starts_with
void starts_with_example() safe {
  vector<int> v = {1, 2, 3};
  vector<int> part = {1, 2};
  assert(starts_with(v.slice(), part.slice()));
}

// example: ends_with
void ends_with_example() safe {
  vector<int> v = {1, 2, 3};
  vector<int> part = {2, 3};
  assert(ends_with(v.slice(), part.slice()));
}

// example: mismatch
void mismatch_example() safe {
  vector<int> a = {1, 2, 3};
  vector<int> b = {1, 9, 3};
  assert(mismatch(a.slice(), b.slice()).or_panic() == 1);
  assert(mismatch(a.slice(), a.slice()).is_none());
}

// example: min_element
void min_element_example() safe {
  vector<int> v = {3, 1, 2, 1};
  assert(min_element(v.slice()).or_panic() == 1);
}

// example: max_element
void max_element_example() safe {
  vector<int> v = {1, 3, 2, 3};
  assert(max_element(v.slice()).or_panic() == 1);
}

// example: choose
void choose_example() safe {
  vector<int> v = {1, 2, 3};
  random_engine random(1);
  int chosen = *choose(v.slice(), ^random).or_panic();
  assert(v.contains(chosen));
}

// example: lower_bound
void lower_bound_example() safe {
  vector<int> v = {1, 3, 3, 5};
  assert(lower_bound(v.slice(), 3) == 1);
  assert(lower_bound(v.slice(), 4) == 3);  // where 4 would go
}

// example: upper_bound
void upper_bound_example() safe {
  vector<int> v = {1, 3, 3, 5};
  assert(upper_bound(v.slice(), 3) == 3);
}

// example: binary_search
void binary_search_example() safe {
  vector<int> v = {1, 3, 5};
  assert(binary_search(v.slice(), 3));
  assert(!binary_search(v.slice(), 4));
}

// example: equal_range
void equal_range_example() safe {
  vector<int> v = {1, 3, 3, 5};
  auto range = equal_range(v.slice(), 3);
  assert(range.first == 1 && range.second == 3);
}

// example: lower_bound_by_key
void lower_bound_by_key_example() safe {
  vector<int> v = {10, 21, 20, 30};  // sorted by the tens
  auto tens = [](const int^ x) safe { return *x / 10; };
  assert(lower_bound_by_key(v.slice(), 2, tens) == 1);
}

// example: upper_bound_by_key
void upper_bound_by_key_example() safe {
  vector<int> v = {10, 21, 20, 30};
  auto tens = [](const int^ x) safe { return *x / 10; };
  assert(upper_bound_by_key(v.slice(), 2, tens) == 3);
}

// example: partition_point
void partition_point_example() safe {
  vector<int> v = {2, 4, 6, 1, 3};
  auto even = [](const int^ x) safe { return *x % 2 == 0; };
  assert(partition_point(v.slice(), even) == 3);
}
// end

int main() {
  checked_subslice_example(); checked_split_at_example();
  try_partial_sort_example(); try_rotate_example(); try_swap_ranges_example();
  try_copy_example();
  slice_type(); subscript(); unchecked_subscript(); slice_length();
  slice_pointer(); from_raw_parts(); subslice_example(); split_at_example();
  get_example(); first_example(); last_example(); chunks_example();
  windows_example(); split_example(); to_array_example(); iter_slice();
  iter_array(); make_slice_iterator(); slice_iterator_from_pointers();
  slice_iterator_next(); slice_iterator_next_back(); slice_iterator_take_rest();
  make_chunks_iterator(); chunks_iterator_next(); chunks_iterator_next_back();
  chunks_iterator_take_rest(); make_windows_iterator(); windows_iterator_next();
  windows_iterator_next_back(); make_split_iterator(); split_iterator_next();
  make_array_into_iterator(); array_into_iterator_next(); sort_example();
  stable_sort_example(); sort_by_key_example(); stable_sort_by_key_example();
  partial_sort_example(); nth_element_example(); is_sorted_example();
  merge_example(); reverse_example(); rotate_example(); partition_example();
  stable_partition_example(); swap_ranges_example(); shuffle_example();
  fill_example(); copy_example(); contains_example(); find_example();
  search_example(); equal_elements_example(); starts_with_example();
  ends_with_example(); mismatch_example(); min_element_example();
  max_element_example(); choose_example(); lower_bound_example();
  upper_bound_example(); binary_search_example(); equal_range_example();
  lower_bound_by_key_example(); upper_bound_by_key_example();
  partition_point_example();
}
