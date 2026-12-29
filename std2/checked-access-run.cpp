// The accessors that return an optional where another member panics:
// vector and deque get, get_mut, first, last, first_mut, last_mut; peek on
// stack, queue and priority_queue; checked_substr on string_view and string;
// checked_add, checked_sub, checked_mul and checked_div on chrono::duration.
// Every case that makes the panicking member panic is tried here, and the
// program must end normally.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>
#include <cstdint>

using namespace std2;

void vector_access() safe {
  vector<string> v;
  assert(v.get(0).is_none() && v.first().is_none() && v.last().is_none());
  assert((mut v.get_mut(0)).is_none());
  assert((mut v.first_mut()).is_none() && (mut v.last_mut()).is_none());

  mut v.push_back(string("a"));
  // With one element the first is the last.
  assert(*v.first().or_panic() == "a" && *v.last().or_panic() == "a");
  mut v.push_back(string("b"));
  mut v.push_back(string("c"));

  assert(*v.get(0).or_panic() == "a");
  assert(*v.get(2).or_panic() == "c");
  assert(v.get(3).is_none());
  assert(v.get(std::size_t(-1)).is_none());

  mut (mut v.get_mut(1)).or_panic()->append("!");
  mut (mut v.first_mut()).or_panic()->append("1");
  mut (mut v.last_mut()).or_panic()->append("3");
  assert(v[0] == "a1" && v[1] == "b!" && v[2] == "c3");
  assert((mut v.get_mut(3)).is_none());

  // A match takes the element or the other path, with no panic either way.
  std::size_t total = 0;
  for (std::size_t i = 0; i < 5; ++i) {
    match (v.get(i)) {
      .some(s) => total += s->size();
      .none    => total += 100;
    };
  }
  assert(total == 206);
}

void deque_access() safe {
  deque<int> d;
  assert(d.get(0).is_none() && d.first().is_none() && d.last().is_none());
  assert((mut d.get_mut(0)).is_none());
  assert((mut d.first_mut()).is_none() && (mut d.last_mut()).is_none());

  // Elements on both sides of the end of the ring's memory.
  mut d.push_back(2);
  mut d.push_back(3);
  mut d.push_front(1);
  mut d.push_front(0);
  for (std::size_t i = 0; i < 4; ++i)
    assert(*d.get(i).or_panic() == int(i));
  assert(d.get(4).is_none());
  assert(*d.first().or_panic() == 0 && *d.last().or_panic() == 3);

  *(mut d.get_mut(0)).or_panic() = 10;
  *(mut d.get_mut(3)).or_panic() = 13;
  assert(d[0] == 10 && d[3] == 13);
  *(mut d.first_mut()).or_panic() += 1;
  *(mut d.last_mut()).or_panic() += 1;
  assert(*d.front() == 11 && *d.back() == 14);
  assert((mut d.get_mut(4)).is_none());

  mut d.clear();
  assert(d.first().is_none() && d.last().is_none());
}

void adaptor_peeks() safe {
  stack<int> s;
  assert(s.peek().is_none() && (mut s.peek_mut()).is_none());
  mut s.push(1);
  mut s.push(2);
  assert(*s.peek().or_panic() == 2);
  *(mut s.peek_mut()).or_panic() = 5;
  assert(mut s.pop().or_panic() == 5);
  assert(*s.peek().or_panic() == 1);
  mut s.pop();
  assert(s.peek().is_none());

  queue<int> q;
  assert(q.peek().is_none() && q.peek_back().is_none());
  mut q.push(1);
  assert(*q.peek().or_panic() == 1 && *q.peek_back().or_panic() == 1);
  mut q.push(2);
  assert(*q.peek().or_panic() == 1 && *q.peek_back().or_panic() == 2);
  mut q.pop();
  mut q.pop();
  assert(q.peek().is_none() && q.peek_back().is_none());

  priority_queue<int> h;
  assert(h.peek().is_none());
  mut h.push(3);
  mut h.push(9);
  mut h.push(5);
  assert(*h.peek().or_panic() == 9);
  mut h.pop();
  assert(*h.peek().or_panic() == 5);
}

void checked_substrings() safe {
  string_view v = "aé!";  // a is 1 code unit, é is 2, ! is 1
  assert(v.size() == 4);
  assert(v.checked_substr(0).or_panic() == v);
  assert(v.checked_substr(4).or_panic().empty());   // the end is a position
  assert(v.checked_substr(5).is_none());            // past the end
  assert(v.checked_substr(string_view::npos).is_none());
  assert(v.checked_substr(2).is_none());            // starts inside é
  assert(v.checked_substr(0, 2).is_none());         // ends inside é
  assert(v.checked_substr(1, 2).or_panic() == "é");
  assert(v.checked_substr(3, 100).or_panic() == "!");  // n is clipped
  assert(v.checked_substr(0, 0).or_panic().empty());

  string s("aé!");
  assert(s.checked_substr(1, 2).or_panic() == "é");
  assert(s.checked_substr(2).is_none());
  assert(s.checked_substr(5).is_none());
  assert(string().checked_substr(0).or_panic().empty());
  assert(string().checked_substr(1).is_none());
}

void checked_durations() safe {
  namespace chrono = std2::chrono;
  chrono::duration longest(INT64_MAX);
  chrono::duration lowest(INT64_MIN);
  chrono::duration one(1);

  assert(chrono::seconds(2).checked_add(chrono::seconds(3)).or_panic() == chrono::seconds(5));
  assert(longest.checked_add(one).is_none());
  assert(lowest.checked_add(chrono::duration(-1)).is_none());
  assert(longest.checked_add(lowest).or_panic() == chrono::duration(-1));

  assert(chrono::seconds(2).checked_sub(chrono::seconds(3)).or_panic() == chrono::seconds(-1));
  assert(lowest.checked_sub(one).is_none());
  assert(chrono::duration().checked_sub(lowest).is_none());
  assert(chrono::duration().checked_sub(longest).or_panic() == chrono::duration(INT64_MIN + 1));

  assert(chrono::seconds(2).checked_mul(3).or_panic() == chrono::seconds(6));
  assert(longest.checked_mul(2).is_none());
  assert(lowest.checked_mul(-1).is_none());
  assert(longest.checked_mul(0).or_panic() == chrono::duration());

  assert(chrono::nanoseconds(7).checked_div(2).or_panic() == chrono::nanoseconds(3));
  assert(chrono::nanoseconds(-7).checked_div(2).or_panic() == chrono::nanoseconds(-3));
  assert(one.checked_div(0).is_none());
  assert(lowest.checked_div(-1).is_none());
  assert(longest.checked_div(-1).or_panic() == chrono::duration(INT64_MIN + 1));
}

// The caller's side: a match handles the value and the absence of one, so
// neither path can panic.
int value_or(optional<const int^> o, int otherwise) safe {
  return match (o) {
    .some(x) => *x;
    .none    => otherwise;
  };
}

bool store(int^ x, int value) safe {
  *x = value;
  return true;
}

// Writes value through the borrow if there is one, and says whether it did.
bool set_if_some(optional<int^> o, int value) safe {
  return match (o) {
    .some(x) => store(x, value);
    .none    => false;
  };
}

std::size_t size_or(optional<string_view> o, std::size_t otherwise) safe {
  return match (o) {
    .some(text) => text.size();
    .none       => otherwise;
  };
}

std::int64_t count_or(optional<chrono::duration> o, std::int64_t otherwise) safe {
  return match (o) {
    .some(d) => d.count();
    .none    => otherwise;
  };
}

void handled_with_match() safe {
  // Each member twice: once where it has a value, once where it has none.
  vector<int> v = {10, 20, 30};
  vector<int> no_v;
  assert(value_or(v.get(1), -1) == 20      && value_or(v.get(3), -1) == -1);
  assert(value_or(v.first(), -1) == 10     && value_or(no_v.first(), -1) == -1);
  assert(value_or(v.last(), -1) == 30      && value_or(no_v.last(), -1) == -1);
  assert(set_if_some(mut v.get_mut(1), 21) && !set_if_some(mut v.get_mut(3), 0));
  assert(set_if_some(mut v.first_mut(), 11) && !set_if_some(mut no_v.first_mut(), 0));
  assert(set_if_some(mut v.last_mut(), 31) && !set_if_some(mut no_v.last_mut(), 0));
  assert((v == vector<int>{11, 21, 31}) && no_v.empty());

  deque<int> d = {10, 20, 30};
  deque<int> no_d;
  assert(value_or(d.get(1), -1) == 20      && value_or(d.get(3), -1) == -1);
  assert(value_or(d.first(), -1) == 10     && value_or(no_d.first(), -1) == -1);
  assert(value_or(d.last(), -1) == 30      && value_or(no_d.last(), -1) == -1);
  assert(set_if_some(mut d.get_mut(1), 21) && !set_if_some(mut d.get_mut(3), 0));
  assert(set_if_some(mut d.first_mut(), 11) && !set_if_some(mut no_d.first_mut(), 0));
  assert(set_if_some(mut d.last_mut(), 31) && !set_if_some(mut no_d.last_mut(), 0));
  assert(d[0] == 11 && d[1] == 21 && d[2] == 31 && no_d.empty());

  stack<int> s;
  assert(value_or(s.peek(), -1) == -1 && !set_if_some(mut s.peek_mut(), 0));
  mut s.push(7);
  assert(value_or(s.peek(), -1) == 7 && set_if_some(mut s.peek_mut(), 8));
  assert(*s.top() == 8);

  queue<int> q;
  assert(value_or(q.peek(), -1) == -1 && value_or(q.peek_back(), -1) == -1);
  mut q.push(1);
  mut q.push(2);
  assert(value_or(q.peek(), -1) == 1 && value_or(q.peek_back(), -1) == 2);

  priority_queue<int> h;
  assert(value_or(h.peek(), -1) == -1);
  mut h.push(4);
  mut h.push(6);
  assert(value_or(h.peek(), -1) == 6);

  string_view text = "one two";
  assert(size_or(text.checked_substr(4), 99) == 3);
  assert(size_or(text.checked_substr(8), 99) == 99);
  string owned("one two");
  assert(size_or(owned.checked_substr(0, 3), 99) == 3);
  assert(size_or(owned.checked_substr(8), 99) == 99);

  chrono::duration longest(INT64_MAX);
  chrono::duration lowest(INT64_MIN);
  chrono::duration two(2);
  assert(count_or(two.checked_add(two), -1) == 4 && count_or(longest.checked_add(two), -1) == -1);
  assert(count_or(two.checked_sub(two), -1) == 0 && count_or(lowest.checked_sub(two), -1) == -1);
  assert(count_or(two.checked_mul(3), -1) == 6   && count_or(longest.checked_mul(3), -1) == -1);
  assert(count_or(two.checked_div(2), -1) == 1   && count_or(two.checked_div(0), -1) == -1);
}

int main() {
  handled_with_match();
  vector_access();
  deque_access();
  adaptor_peeks();
  checked_substrings();
  checked_durations();
}
