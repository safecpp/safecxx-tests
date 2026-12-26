// The examples of spec/std2-guide/language-support.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; a section named 'setup' is shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: string_constant setup
std::size_t length_of(string_constant<char> s) safe {
  return (*s.text())~length;
}

// example: string_constant
void string_constant_example() safe {
  assert(length_of("hello") == 5);
}

// example: text
void text_example() safe {
  string_constant<char> s = "abc";
  const [char; dyn]^/static units = s.text();
  assert((*units)~length == 3);  // the null at the end isn't included
  assert(units[0] == 'a');
}

// example: initializer_list setup
class bag {
  vector<string> items_;

public:
  bag(initializer_list<string> items) safe {
    while (true) {
      optional<string> item = mut items.next();
      if (item.is_none()) break;
      mut items_.push_back((rel item).or_panic());
    }
  }

  std::size_t size(const self^) safe { return self->items_.size(); }
};

// example: initializer_list
void initializer_list_example() safe {
  bag b = {string("pen"), string("key")};
  assert(b.size() == 2);
  initializer_list<int> none;
  assert(none.size() == 0);
}

// example: next setup
int first_of(initializer_list<int> list) safe {
  return (mut list.next()).unwrap_or(-1);
}

// example: next
void next_example() safe {
  assert(first_of({4, 5, 6}) == 4);
  assert(first_of({}) == -1);
}

// example: size setup
std::size_t left_after_one(initializer_list<int> list) safe {
  mut list.next();
  return list.size();
}

// example: size
void size_example() safe {
  assert(left_after_one({4, 5, 6}) == 2);
}

// example: slice setup
int largest(initializer_list<int> list) safe {
  sort(mut list.slice());
  const [int; dyn]^ sorted = list.slice();
  return sorted[(*sorted)~length - 1];
}

// example: slice
void slice_example() safe {
  assert(largest({4, 9, 6}) == 9);
}

// example: data setup
int second_of(initializer_list<int> list) safe {
  assert(list.size() >= 2);
  const int* p = list.data();
  unsafe { return p[1]; }  // there are at least two
}

// example: data
void data_example() safe {
  assert(second_of({4, 5, 6}) == 5);
}

// example: advance setup
int sum_of_two(initializer_list<int> list) safe {
  assert(list.size() >= 2);
  unsafe {
    const int* p = list.data();
    int sum = p[0] + p[1];
    mut list.advance(2);  // the first two have been taken
  }
  assert(list.size() == 1);
  return sum;
}

// example: advance
void advance_example() safe {
  assert(sum_of_two({4, 5, 6}) == 9);
}

// example: ~initializer_list setup
void ignore(initializer_list<rc<int>> list) safe {}

// example: ~initializer_list
void list_destructor_example() safe {
  rc<int> counted(1);
  ignore({cpy counted, cpy counted});
  assert(counted.strong_count() == 1);  // both copies are gone
}

// example: send
void send_example() safe {
  static_assert(vector<int>~is_send);
  static_assert(!rc<int>~is_send);  // its count isn't atomic
  static_assert(impl<arc<int>, send>);
}

// example: sync
void sync_example() safe {
  static_assert(vector<int>~is_sync);
  static_assert(!cell<int>~is_sync);  // changes through a shared borrow
  static_assert(impl<mutex<cell<int>>, sync>);
}

// example: Overriding send and sync setup
// Owned by a C library that may be called from any thread.
class [[unsafe::send, unsafe::sync]] handle {
  void* unsafe raw_ = nullptr;

public:
  bool is_open(const self^) safe { return self->raw_ != nullptr; }
};

// example: Overriding send and sync
void override_example() safe {
  static_assert(!impl<void*, send>);
  static_assert(handle~is_send && handle~is_sync);
}

// example: no_runtime_check setup
class week {
  [int; 7] hours_ = {8, 8, 8, 8, 8, 0, 0};

public:
  const int^ operator[](const self^, std::size_t day) safe {
    return ^const self->hours_[day];  // checked
  }

  // Precondition: day < 7.
  const int^ operator[](const self^, std::size_t day, no_runtime_check) {
    return ^const self->hours_[day; unsafe];
  }
};

// example: no_runtime_check
void no_runtime_check_example() safe {
  week w;
  assert(w[4] == 8);
  int sum = 0;
  for (std::size_t day : views::iota(std::size_t(0), 7))
    sum += w[day; unsafe];  // day is less than 7
  assert(sum == 40);
}

// example: safety::unwrap setup
choice reply {
  [[safety::unwrap]] text(string),
  refused,
  failed(int)
};

reply shout(reply r) safe {
  string s = return? rel r;  // returns here unless r is .text
  mut s.push_back('!');
  return .text(rel s);
}

// example: safety::unwrap
void unwrap_example() safe {
  bool shouted = match (shout(.text(string("hi")))) -> bool {
    .text(s) => s == "hi!";
    _ => false;
  };
  bool passed_on = match (shout(.failed(3))) -> bool {
    .failed(code) => code == 3;
    _ => false;
  };
  assert(shouted && passed_on);
}

// example: return? setup
optional<int> sum_of_ends(const vector<int>^ v) safe {
  auto it = v->iter();
  const int^ first = return? mut it.next();
  const int^ last = return? mut it.next_back();
  return .some(*first + *last);
}

// example: return?
void return_example() safe {
  vector<int> v = {1, 2, 3};
  assert(sum_of_ends(^const v) == optional<int>(.some(4)));
  vector<int> none;
  assert(sum_of_ends(^const none).is_none());
}

// example: break?
void break_example() safe {
  vector<int> v = {1, 2, 3};
  int sum = 0;
  while (true) {
    int x = break? mut v.pop_back();
    sum += x;
  }
  assert(sum == 6);
}

// example: continue?
void continue_example() safe {
  vector<optional<int>> readings;
  mut readings.push_back(.some(4));
  mut readings.push_back(.none);
  mut readings.push_back(.some(5));
  int sum = 0;
  for (optional<int> r : rel readings)
    sum += continue? rel r;
  assert(sum == 9);
}
// end

int main() {
  string_constant_example(); text_example(); initializer_list_example();
  next_example(); size_example(); slice_example(); data_example(); advance_example();
  list_destructor_example(); send_example(); sync_example(); override_example();
  no_runtime_check_example(); unwrap_example(); return_example(); break_example();
  continue_example();
}
