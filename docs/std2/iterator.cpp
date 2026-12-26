// The examples of spec/std2-guide/iterator.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; a section named 'setup' is shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: next setup
struct countdown {
  int left;
};

impl countdown : iterator {
  using item_type = int;

  optional<int> next(self^) safe override {
    if (self->left == 0) return .none;
    return .some(self->left--);
  }
};

// example: next
void next_example() safe {
  countdown c{2};
  assert(mut c.iterator::next() == optional<int>(.some(2)));
  assert(mut c.iterator::next() == optional<int>(.some(1)));
  assert((mut c.iterator::next()).is_none());
}

// example: item_type
void item_type_example() safe {
  using item = impl<countdown, iterator>::item_type;
  item first = impl<countdown, iterator>::next(^mut countdown{3}).or_panic();
  assert(first == 3);
  static_assert(__is_same(item, int));
}

// example: iterator in a template setup
template<iterator I>
std::size_t length_of(I it) safe {
  std::size_t n = 0;
  while (impl<I, iterator>::next(^it).is_some()) ++n;
  return n;
}

// example: iterator in a template
void constraint_example() safe {
  vector<int> v = {10, 20, 30};
  assert(length_of(v.iter()) == 3);
  assert(length_of(countdown{5}) == 5);
}

// example: iter setup
struct down_from {
  int start;
};

impl down_from : make_iter {
  using iter_type = countdown;
  using iter_mut_type = countdown;
  using into_iter_type = countdown;

  iter_type iter(const self^) safe override { return countdown{self->start}; }
  iter_mut_type iter(self^) safe override { return countdown{self->start}; }
  into_iter_type iter(self) safe override { return countdown{self.start}; }
};

// example: iter
void iter_example() safe {
  down_from d{3};
  int sum = 0;
  for (int i : d)
    sum += i;
  assert(sum == 6);
}

// example: iter_type
void iter_type_example() safe {
  using shared = impl<down_from, make_iter>::iter_type;
  static_assert(__is_same(shared, countdown));
}

// example: iter_mut_type
void iter_mut_type_example() safe {
  using changing = impl<vector<int>, make_iter>::iter_mut_type;
  using item = impl<changing, iterator>::item_type;
  static_assert(__is_same(item, int^));
}

// example: into_iter_type
void into_iter_type_example() safe {
  using consuming = impl<vector<int>, make_iter>::into_iter_type;
  using item = impl<consuming, iterator>::item_type;
  static_assert(__is_same(item, int));
}

// example: range-based for
void for_example() safe {
  vector<int> v = {1, 2, 3};
  int sum = 0;
  for (const int^ x : v)  // borrows each element
    sum += *x;
  for (int^ x : ^v)       // borrows each element, to change it
    *x *= 10;
  for (int x : rel v)     // uses up the vector
    sum += x;
  assert(sum == 6 + 60);
}

// example: An iterator over borrowed elements setup
class backwards/(a) {
  const [int; dyn]^/a items_;
  std::size_t left_;

public:
  explicit backwards(const [int; dyn]^/a items) safe
    : items_(items), left_((*items)~length) {}

  optional<const int^/a> next(self^) safe {
    if (self->left_ == 0) return .none;
    --self->left_;
    return .some(^const self->items_[self->left_]);
  }
};

impl backwards : iterator {
  using item_type = const int^;
  optional<item_type> next(self^) safe override { return self.next(); }
};

// example: An iterator over borrowed elements
void borrowing_example() safe {
  vector<int> v = {1, 2, 3};
  backwards it(v.slice());
  const int^ last = (mut it.next()).or_panic();
  const int^ middle = (mut it.next()).or_panic();  // 'last' is still in use
  assert(*last == 3 && *middle == 2);
}

// example: An iterator over another iterator setup
template<class I>
class every_second {
  I source_;

public:
  using item_type = typename impl<I, iterator>::item_type;

  explicit every_second(I source) safe : source_(rel source) {}

  optional<item_type> next(self^) safe {
    if (impl<I, iterator>::next(^self->source_).is_none()) return .none;
    return impl<I, iterator>::next(^self->source_);
  }
};

template<class I>
impl every_second<I> : iterator {
  using item_type = typename impl<I, iterator>::item_type;
  optional<item_type> next(self^) safe override { return self.next(); }
};

// example: An iterator over another iterator
void adaptor_example() safe {
  every_second it(views::iota(0, 6));
  auto rest = to<vector<int>>(rel it);
  assert((rest == vector<int>{1, 3, 5}));
}

// example: An iterator as a range setup
struct squares {
  int next_root;
  int end;
};

impl squares : iterator {
  using item_type = int;

  optional<int> next(self^) safe override {
    if (self->next_root == self->end) return .none;
    int root = self->next_root++;
    return .some(root * root);
  }
};

impl squares : make_iter {
  using iter_type = squares;
  using iter_mut_type = squares;
  using into_iter_type = squares;

  iter_type iter(const self^) safe override { return *self; }
  iter_mut_type iter(self^) safe override { return *self; }
  into_iter_type iter(self) safe override { return self; }
};

// example: An iterator as a range
void self_range_example() safe {
  squares s{1, 4};
  int sum = 0;
  for (int x : s)       // goes through a copy of 's'
    sum += x;
  for (int x : rel s)   // uses up 's'
    sum += x;
  assert(sum == 2 * (1 + 4 + 9));
}

// example: next_back setup
class numbers_to {
  int first_ = 1;
  int last_;

public:
  explicit numbers_to(int last) safe : last_(last) {}

  optional<int> next(self^) safe {
    if (self->first_ > self->last_) return .none;
    return .some(self->first_++);
  }

  optional<int> next_back(self^) safe {
    if (self->first_ > self->last_) return .none;
    return .some(self->last_--);
  }
};

impl numbers_to : iterator {
  using item_type = int;
  optional<int> next(self^) safe override { return self.next(); }
};

// example: next_back
void next_back_example() safe {
  numbers_to n(4);
  assert(mut n.next_back() == optional<int>(.some(4)));
  assert(mut n.next() == optional<int>(.some(1)));
  auto rest = to<vector<int>>(views::reverse(rel n));
  assert((rest == vector<int>{3, 2}));
}
// end

int main() {
  item_type_example(); next_example(); constraint_example(); iter_type_example();
  iter_mut_type_example(); into_iter_type_example(); iter_example(); for_example();
  borrowing_example(); adaptor_example(); self_range_example(); next_back_example();
}
