// The examples of spec/std2-guide/iterator-functions.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; a section named 'setup' is shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: fold_left
void fold_left_example() safe {
  vector<int> digits = {1, 2, 3};
  auto add_digit = [](int n, const int^ d) safe { return n * 10 + *d; };
  int number = fold_left(digits.iter(), 0, add_digit);
  assert(number == 123);
}

// example: count
void count_example() safe {
  assert(count(string_view("one two three").split_whitespace()) == 3);
}

// example: sum
void sum_example() safe {
  vector<int> v = {1, 2, 3};
  assert(sum(v.iter()) == 6);
  assert(sum(views::empty<double>()) == 0.0);
}

// example: product
void product_example() safe {
  assert(product(views::iota(1, 6)) == 120);
}

// example: checked_sum
void checked_sum_example() safe {
  vector<int> v = {1, 2, 3};
  assert(checked_sum(v.iter()).or_panic() == 6);
  assert(checked_product(views::iota(1, 6)).or_panic() == 120);
  vector<int> large = {2000000000, 2000000000};
  assert(checked_sum(large.iter()).is_none());      // more than an int holds
  assert(checked_product(large.iter()).is_none());
}

// example: any_of
void any_of_example() safe {
  vector<int> v = {1, 2, 3};
  assert(any_of(v.iter(), [](const int^ x) safe { return *x == 2; }));
  assert(!any_of(views::empty<int>(), [](int) safe { return true; }));
}

// example: all_of
void all_of_example() safe {
  vector<int> v = {1, 2, 3};
  assert(all_of(v.iter(), [](const int^ x) safe { return *x > 0; }));
  assert(all_of(views::empty<int>(), [](int) safe { return false; }));
}

// example: none_of
void none_of_example() safe {
  vector<int> v = {1, 2, 3};
  assert(none_of(v.iter(), [](const int^ x) safe { return *x > 5; }));
}

// example: find_if
void find_if_example() safe {
  vector<int> v = {3, 8, 5};
  auto above_4 = [](const int^ const^ x) safe { return **x > 4; };
  int^ found = find_if(mut v.iter(), above_4).or_panic();
  *found = 0;
  assert((v == vector<int>{3, 0, 5}));
}

// example: position
void position_example() safe {
  vector<int> v = {3, 8, 5};
  auto at = position(v.iter(), [](const int^ x) safe { return *x == 5; });
  assert(at == optional<std::size_t>(.some(2)));
}

// example: min
void min_example() safe {
  vector<int> v = {3, 8, 5};
  assert(*min(v.iter()).or_panic() == 3);
  assert(min(views::empty<int>()).is_none());
}

// example: max
void max_example() safe {
  vector<string> names = {string("Ada"), string("Grace"), string("Alan")};
  assert(*max(names.iter()).or_panic() == "Grace");
}

// example: min_by_key
void min_by_key_example() safe {
  vector<string> names = {string("Grace"), string("Ada"), string("Bob")};
  auto length = [](const string^ const^ s) safe { return (**s).size(); };
  const string^ shortest = min_by_key(names.iter(), length).or_panic();
  assert(*shortest == "Ada");  // the first of the two
}

// example: max_by_key
void max_by_key_example() safe {
  vector<string> names = {string("Grace"), string("Ada"), string("Ellen")};
  auto length = [](const string^ const^ s) safe { return (**s).size(); };
  const string^ longest = max_by_key(names.iter(), length).or_panic();
  assert(*longest == "Ellen");  // the last of the two
}

// example: to_vector
void to_vector_example() safe {
  auto words = to_vector(string_view("a b c").split_whitespace());
  assert(words.size() == 3 && words[2] == "c");
}

// example: to
void to_example() safe {
  auto s = to<set<int>>(views::iota(0, 3));
  auto text = to<string>(views::repeat(U'z', 3));
  auto m = to<map<std::size_t, char32_t>>(views::enumerate(string_view("ab").chars()));
  std::size_t second = 1;
  assert(s.size() == 3);
  assert(text == "zzz");
  assert(*m.get(^const second).or_panic() == U'b');
}

// example: to with only the template
void to_template_example() safe {
  vector<int> v = {4, 9};
  auto borrows = to<vector>(v.iter());  // holds borrows of the elements of 'v'
  assert(*borrows[0] == 4 && *borrows[1] == 9);
}

// end

int main() {
  fold_left_example(); count_example(); sum_example(); product_example();
  checked_sum_example();
  any_of_example(); all_of_example(); none_of_example(); find_if_example();
  position_example(); min_example(); max_example(); min_by_key_example();
  max_by_key_example(); to_vector_example(); to_example(); to_template_example();
}
