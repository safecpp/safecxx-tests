// The examples of spec/std2-guide/views.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; a section named 'setup' is shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: transform
void transform_example() safe {
  vector<int> v = {1, 2, 3};
  auto twice = [](const int^ x) safe { return *x * 2; };
  auto doubled = to<vector<int>>(views::transform(v.iter(), twice));
  assert((doubled == vector<int>{2, 4, 6}));
}

// example: transform to a borrow setup
struct point {
  int x;
  int y;
};

// example: transform to a borrow
void projection_example() safe {
  vector<point> points = {point{1, 10}, point{2, 20}};
  auto y_of = [](point^ p) safe { return ^p->y; };
  for (int^ y : views::transform(mut points.iter(), y_of))
    *y += 1;
  assert(points[0].y == 11 && points[1].y == 21);
}

// example: filter
void filter_example() safe {
  vector<int> v = {1, 2, 3, 4};
  int sum = 0;
  auto is_even = [](const int^ const^ x) safe { return **x % 2 == 0; };
  for (const int^ x : views::filter(v.iter(), is_even))
    sum += *x;
  assert(sum == 2 + 4);
}

// example: take
void take_example() safe {
  auto first = to<vector<int>>(views::take(views::iota(1), 3));  // iota(1) has no end
  assert((first == vector<int>{1, 2, 3}));
}

// example: drop
void drop_example() safe {
  auto rest = to<vector<int>>(views::drop(views::iota(0, 5), 2));
  assert((rest == vector<int>{2, 3, 4}));
}

// example: take_while
void take_while_example() safe {
  vector<int> v = {1, 2, 9, 3};
  auto below_5 = [](const int^ x) safe { return *x < 5; };
  auto small = to<vector<int>>(views::take_while((rel v).into_iter(), below_5));
  assert((small == vector<int>{1, 2}));
}

// example: drop_while
void drop_while_example() safe {
  vector<int> v = {1, 2, 9, 3};
  auto below_5 = [](const int^ x) safe { return *x < 5; };
  auto rest = to<vector<int>>(views::drop_while((rel v).into_iter(), below_5));
  assert((rest == vector<int>{9, 3}));
}

// example: stride
void stride_example() safe {
  auto tens = to<vector<int>>(views::stride(views::iota(0, 35), 10));
  assert((tens == vector<int>{0, 10, 20, 30}));
}

// example: enumerate
void enumerate_example() safe {
  vector<string> names = {string("Ada"), string("Grace")};
  for (pair<std::size_t, const string^> p : views::enumerate(names.iter()))
    assert(*p.second == names[p.first]);
}

// example: scan
void scan_example() safe {
  vector<int> v = {1, 2, 3, 4};
  auto add = [](int^ total, const int^ x) safe -> optional<int> {
    *total += *x;
    if (*total > 6) return .none;
    return .some(*total);
  };
  auto totals = to<vector<int>>(views::scan(v.iter(), 0, add));
  assert((totals == vector<int>{1, 3, 6}));
}

// example: reverse
void reverse_example() safe {
  auto down = to<vector<int>>(views::reverse(views::iota(1, 4)));
  assert((down == vector<int>{3, 2, 1}));
}

// example: chunk
void chunk_example() safe {
  auto pieces = views::chunk(views::iota(0, 5), 2);
  assert(((mut pieces.next()).or_panic() == vector<int>{0, 1}));
  assert(((mut pieces.next()).or_panic() == vector<int>{2, 3}));
  assert(((mut pieces.next()).or_panic() == vector<int>{4}));
  assert((mut pieces.next()).is_none());
}

// example: slide
void slide_example() safe {
  auto runs = views::slide(views::iota(0, 4), 3);
  assert(((mut runs.next()).or_panic() == vector<int>{0, 1, 2}));
  assert(((mut runs.next()).or_panic() == vector<int>{1, 2, 3}));
  assert((mut runs.next()).is_none());
}

// example: join
void join_example() safe {
  vector<vector<int>> rows = {vector<int>{1, 2}, vector<int>{3}};
  auto items_of = [](const vector<int>^ row) safe { return row.iter(); };
  int sum = 0;
  for (const int^ x : views::join(views::transform(rows.iter(), items_of)))
    sum += *x;
  assert(sum == 6);
}

// example: flat_map
void flat_map_example() safe {
  auto below = [](int n) safe { return views::iota(0, n); };
  auto counts = to<vector<int>>(views::flat_map(views::iota(1, 4), below));
  assert((counts == vector<int>{0, 0, 1, 0, 1, 2}));
}

// example: zip
void zip_example() safe {
  vector<string> names = {string("Ada"), string("Grace")};
  vector<int> ages = {36, 85, 7};
  int sum = 0;
  for (pair<const string^, const int^> p : views::zip(names.iter(), ages.iter())) {
    assert(!p.first->empty());
    sum += *p.second;
  }
  assert(sum == 36 + 85);  // 7 has no partner
}

// example: zip of three
void zip3_example() safe {
  vector<int> a = {1, 2};
  vector<int> b = {10, 20};
  int sum = 0;
  for ((const int^, const int^, int) t : views::zip(a.iter(), b.iter(), views::iota(100)))
    sum += *t.0 * *t.1 + t.2;
  assert(sum == (10 + 100) + (40 + 101));
}

// example: concat
void concat_example() safe {
  auto all = to<vector<int>>(
      views::concat(views::iota(0, 2), views::iota(5, 7), views::iota(9, 10)));
  assert((all == vector<int>{0, 1, 5, 6, 9}));
}

// example: iota
void iota_example() safe {
  int sum = 0;
  for (int i : views::iota(1, 4))
    sum += i;
  assert(sum == 6);
  auto from_ten = views::iota(10);
  assert((mut from_ten.next()).or_panic() == 10);
  assert((mut from_ten.next()).or_panic() == 11);
}

// example: repeat
void repeat_example() safe {
  assert((to<vector<int>>(views::repeat(7, 3)) == vector<int>{7, 7, 7}));
  auto endless = views::repeat(string("ab"));
  assert((mut endless.next()).or_panic() == "ab");
}

// example: single
void single_example() safe {
  auto it = to<vector<int>>(views::concat(views::single(0), views::single(9)));
  assert((it == vector<int>{0, 9}));
}

// example: empty
void empty_example() safe {
  auto it = views::empty<int>();
  assert((mut it.next()).is_none());
}

// example: by_ref
void by_ref_example() safe {
  auto it = views::iota(0, 6);
  int first_two = sum(views::take(views::by_ref(^it), 2));
  int others = sum(rel it);
  assert(first_two == 0 + 1);
  assert(others == 2 + 3 + 4 + 5);
}

// example: by_ref in a loop
void by_ref_loop_example() safe {
  vector<int> v = {1, 2, 0, 3, 4};
  auto it = v.iter();
  for (const int^ x : views::by_ref(^it))
    if (*x == 0) break;
  assert(*(mut it.next()).or_panic() == 3);
}

// example: peekable
void peekable_example() safe {
  auto it = views::peekable(string_view("  x").chars());
  auto is_space = [](const char32_t^ c) safe { return *c == U' '; };
  while ((mut it.next_if(is_space)).is_some()) {}
  assert((mut it.next()).or_panic() == U'x');
}

// example: peek
void peek_example() safe {
  auto it = views::peekable(views::iota(5, 7));
  assert(*(mut it.peek()).or_panic() == 5);
  assert((mut it.next()).or_panic() == 5);  // peek didn't take it
  assert(*(mut it.peek()).or_panic() == 6);
}

// example: next_if
void next_if_example() safe {
  auto it = views::peekable(views::iota(4, 6));
  auto is_even = [](const int^ x) safe { return *x % 2 == 0; };
  assert(mut it.next_if(is_even) == optional<int>(.some(4)));
  assert((mut it.next_if(is_even)).is_none());  // 5 isn't even
  assert((mut it.next()).or_panic() == 5);      // and is still there
}

// example: next
void next_example() safe {
  auto it = views::take(views::iota(7), 1);
  assert((mut it.next()).or_panic() == 7);
  assert((mut it.next()).is_none());
}

// example: next_back
void next_back_example() safe {
  vector<int> v = {1, 2, 3};
  auto tens = views::transform(v.iter(), [](const int^ x) safe { return *x * 10; });
  assert((mut tens.next_back()).or_panic() == 30);
  assert((mut tens.next()).or_panic() == 10);
  assert((mut tens.next_back()).or_panic() == 20);
  assert((mut tens.next_back()).is_none());
}

// example: item_type
void item_type_example() safe {
  auto it = views::enumerate(views::iota(0, 3));
  static_assert(__is_same(decltype(it)::item_type, pair<std::size_t, int>));
}

// example: A view in a loop
void copying_example() safe {
  vector<int> v = {1, 2, 3};
  auto doubled = views::transform(v.iter(), [](const int^ x) safe { return *x * 2; });
  int sum = 0;
  for (int x : doubled) sum += x;
  for (int x : doubled) sum += x;  // starts again
  assert(sum == 12 + 12);

  auto above_1 = [](const int^ const^ x) safe { return **x > 1; };
  auto large = views::filter(mut v.iter(), above_1);
  for (int^ x : rel large) *x = 0;  // 'rel' is needed
  assert((v == vector<int>{1, 0, 0}));
}
// end

int main() {
  transform_example(); projection_example(); filter_example(); take_example();
  drop_example(); take_while_example(); drop_while_example(); stride_example();
  enumerate_example(); scan_example(); reverse_example(); chunk_example();
  slide_example(); join_example(); flat_map_example(); zip_example(); zip3_example();
  concat_example(); iota_example(); repeat_example(); single_example();
  empty_example(); by_ref_example(); by_ref_loop_example(); peekable_example();
  peek_example(); next_if_example(); next_example(); next_back_example();
  item_type_example(); copying_example();
}
