// The examples of spec/std2-guide/generator.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; a section named 'setup' is shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: generator setup
generator<int>/static count_up(int from, int to) safe {
  for (; from != to; ++from)
    co_yield from;
}

// example: generator
void generator_example() safe {
  int sum = 0;
  for (int i : count_up(1, 4))
    sum += i;
  assert(sum == 1 + 2 + 3);
}

// example: generator as an iterator
void adaptor_example() safe {
  auto square = [](int i) safe { return i * i; };
  auto squares = to<vector<int>>(views::transform(count_up(1, 4), square));
  assert((squares == vector<int>{1, 4, 9}));
}

// example: Borrowing setup
generator<string_view> long_words(const string^ text) safe {
  for (string_view word : text->str().split_whitespace())
    if (word.size() > 3) co_yield word;
}

// example: Borrowing
void borrowing_example() safe {
  string text("the quick brown fox");
  std::size_t total = 0;
  for (string_view word : long_words(^const text))
    total += word.size();
  assert(total == 5 + 5);  // "quick" and "brown"
}

// example: Yielding owned values setup
generator<string>/static lines_of(string name) safe {
  string greeting("Hello ");
  mut greeting.append(name.str());
  co_yield rel greeting;
  co_yield rel name;
}

// example: Yielding owned values
void owned_example() safe {
  auto g = lines_of(string("Ada"));
  assert((mut g.next()).or_panic() == "Hello Ada");
  assert((mut g.next()).or_panic() == "Ada");
}

// example: next setup
generator<int> logged(vector<int>^ log) safe {
  mut log->push_back(1);
  co_yield 10;
  mut log->push_back(2);
}

// example: next
void next_example() safe {
  vector<int> log;
  auto g = logged(^log);
  assert(mut g.next() == optional<int>(.some(10)));
  assert((mut g.next()).is_none());
  assert((mut g.next()).is_none());
  drp g;
  assert((log == vector<int>{1, 2}));
}

// example: ~generator
void destructor_example() safe {
  vector<int> log;
  auto g = logged(^log);
  mut g.next();
  drp g;  // the coroutine never runs its last statement
  assert((log == vector<int>{1}));
}
// end

int main() {
  generator_example(); adaptor_example(); borrowing_example(); owned_example();
  next_example(); destructor_example();
}
