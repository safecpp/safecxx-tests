// The core interfaces (cloneable, equal, ordered, hashable, display,
// default_value, error): which built-in and std2 types implement each, what
// the impls compute, a user type that implements them with no operators, and
// generic functions constrained by them; shared borrows, arrays, cells and
// char32_t.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using std2::cloneable;
using std2::equal;
using std2::ordered;
using std2::hashable;
using std2::display;
using std2::default_value;
using std2::ordering;

// A user type that implements the interfaces without any operators.
struct point {
  int x;
  int y;
};

impl point : cloneable {
  point clone(const self^) safe override { return point{ self->x, self->y }; }
};
impl point : equal {
  bool eq(const self^, const point^ rhs) safe override {
    return self->x == rhs->x && self->y == rhs->y;
  }
};
impl point : ordered {
  ordering cmp(const self^, const point^ rhs) safe override {
    if (self->x != rhs->x) return self->x < rhs->x ? ordering::less : ordering::greater;
    if (self->y != rhs->y) return self->y < rhs->y ? ordering::less : ordering::greater;
    return ordering::equal;
  }
};
impl point : hashable {
  std::size_t hash(const self^) safe override {
    return static_cast<std::size_t>(self->x * 31 + self->y);
  }
};
impl point : display {
  void fmt(const self^, std2::string^ out) safe override {
    out.append(std2::string_view("("));
    impl<int, display>::fmt(^const self->x, out);
    out.append(std2::string_view(", "));
    impl<int, display>::fmt(^const self->y, out);
    out.append(std2::string_view(")"));
  }
};
impl point : default_value {
  static point make() safe override { return point{ 0, 0 }; }
};

// operator== as well, which the hash containers compare keys with.
struct tag {
  int id;
  bool operator==(const self^, const tag^ rhs) safe { return self->id == rhs->id; }
};
impl tag : hashable {
  std::size_t hash(const self^) safe override { return static_cast<std::size_t>(self->id); }
};

struct opaque { int v; };
enum class colour { red, green, blue };

// What implements what.
static_assert(impl<int, cloneable> && impl<int, equal> && impl<int, ordered>);
static_assert(impl<int, hashable> && impl<int, display> && impl<int, default_value>);
static_assert(impl<double, cloneable> && impl<double, equal> && impl<double, display>);
static_assert(!impl<double, ordered> && !impl<double, hashable>);
static_assert(impl<bool, display> && impl<char, display> && impl<bool, ordered>);
static_assert(impl<colour, cloneable> && impl<colour, equal> && impl<colour, ordered> && impl<colour, hashable>);
static_assert(!impl<colour, display>);
static_assert(impl<const int^, cloneable> && !impl<int^, cloneable>);
static_assert(impl<int*, cloneable>);
static_assert(impl<[int; 3], equal> && impl<[int; 3], ordered> && impl<[int; 3], hashable>);
static_assert(!impl<[opaque; 3], equal>);
static_assert(!impl<opaque, cloneable> && !impl<opaque, equal> && !impl<opaque, ordered>);
static_assert(!impl<opaque, hashable> && !impl<opaque, display> && !impl<opaque, default_value>);
static_assert(impl<std2::string, cloneable> && impl<std2::string, ordered> && impl<std2::string, display>);
static_assert(impl<std2::string_view, hashable> && impl<std2::string_view, display>);
static_assert(impl<std2::vector<point>, cloneable> && impl<std2::vector<point>, equal>);
static_assert(impl<std2::vector<point>, ordered> && impl<std2::vector<point>, hashable>);
static_assert(!impl<std2::vector<opaque>, cloneable> && !impl<std2::vector<opaque>, equal>);
static_assert(impl<std2::vector<opaque>, default_value>);
static_assert(!impl<std2::vector<double>, ordered>);
static_assert(impl<std2::vector<std2::vector<std2::string>>, cloneable>);
static_assert(impl<std2::box<point>, cloneable> && impl<std2::box<point>, display>);
static_assert(!impl<std2::box<opaque>, cloneable>);
static_assert(impl<std2::rc<opaque>, cloneable> && !impl<std2::rc<opaque>, equal>);
static_assert(impl<std2::optional<std2::string>, cloneable> && impl<std2::optional<opaque>, default_value>);
static_assert(!impl<std2::optional<opaque>, cloneable>);
static_assert(impl<std2::expected<std2::string, int>, cloneable> && impl<std2::expected<int, int>, equal>);
static_assert(impl<std2::pair<int, std2::string>, ordered> && !impl<std2::pair<int, opaque>, ordered>);
static_assert(impl<std2::map<int, std2::string>, cloneable> && impl<std2::map<int, point>, equal>);
static_assert(impl<std2::set<int>, hashable> && impl<std2::deque<point>, cloneable>);
static_assert(impl<std2::unordered_map<int, point>, equal> && impl<std2::unordered_set<int>, cloneable>);
static_assert(impl<std2::parse_error, std2::error> && impl<std2::chrono::duration, ordered>);

// Generic code written against the interfaces only.
template<ordered T>
const T^ largest/(a)(const [T; dyn]^/a s) safe {
  std::size_t best = 0;
  for (std::size_t i = 1; i < (*s)~length; ++i)
    if (impl<T, ordered>::gt(^const s[i], ^const s[best])) best = i;
  return ^const s[best];
}

template<cloneable T>
std2::vector<T> twice(const T^ x) safe {
  std2::vector<T> v{};
  mut v.push_back(std2::clone(x));
  mut v.push_back(std2::clone(x));
  return rel v;
}

template<class T>
constexpr bool can_twice = requires(const T^ x) { twice(x); };
static_assert(can_twice<point> && can_twice<std2::string> && !can_twice<opaque>);

using sv = std2::string_view;

void builtins() safe {
  int a = 3, b = 7;
  CHECK_EQ(std2::clone(^const a), 3);
  CHECK(impl<int, equal>::eq(^const a, ^const a));
  CHECK(impl<int, equal>::ne(^const a, ^const b));
  CHECK(std2::compare(^const a, ^const b) == ordering::less);
  CHECK(std2::compare(^const b, ^const a) == ordering::greater);
  CHECK(std2::compare(^const a, ^const a) == ordering::equal);
  CHECK(impl<int, ordered>::lt(^const a, ^const b));
  CHECK(impl<int, ordered>::le(^const a, ^const a));
  CHECK(impl<int, ordered>::ge(^const b, ^const a));
  CHECK(!impl<int, ordered>::gt(^const a, ^const a));
  CHECK(impl<int, default_value>::make() == 0);
  CHECK(impl<double, default_value>::make() == 0.0);
  CHECK(impl<int, hashable>::hash(^const a) == impl<int, hashable>::hash(^const a));
  CHECK(impl<int, hashable>::hash(^const a) != impl<int, hashable>::hash(^const b));
  std2::hash<int> hi{};
  CHECK(impl<int, hashable>::hash(^const a) == hi(^const a));

  double nan = 0.0 / 0.0;
  CHECK(!impl<double, equal>::eq(^const nan, ^const nan));
  CHECK(impl<double, equal>::ne(^const nan, ^const nan));

  int neg = -42;
  bool yes = true;
  char c = 'x';
  double half = 1.5;
  CHECK(std2::display_string(^const neg).str() == sv("-42"));
  CHECK(std2::display_string(^const yes).str() == sv("true"));
  CHECK(std2::display_string(^const c).str() == sv("x"));
  CHECK(std2::display_string(^const half).str() == sv("1.5"));

  colour r = colour::red, g = colour::green;
  CHECK(std2::compare(^const r, ^const g) == ordering::less);
  CHECK(impl<colour, equal>::eq(^const g, ^const g));

  const int^ ra = ^const a;
  const int^ rb = impl<const int^, cloneable>::clone(^const ra);
  CHECK_EQ(*rb, 3);

  [int; 3] x = { 1, 2, 3 };
  [int; 3] y = { 1, 2, 4 };
  CHECK(impl<[int; 3], equal>::eq(^const x, ^const x));
  CHECK(!impl<[int; 3], equal>::eq(^const x, ^const y));
  CHECK(impl<[int; 3], ordered>::cmp(^const x, ^const y) == ordering::less);
  CHECK(impl<[int; 3], hashable>::hash(^const x) != impl<[int; 3], hashable>::hash(^const y));
}

void user_type() safe {
  point p{ 1, 2 };
  point q = std2::clone(^const p);
  CHECK(p.equal::eq(^const q));
  point r{ 1, 3 };
  CHECK(p.equal::ne(^const r));
  CHECK(p.ordered::lt(^const r));
  CHECK(std2::display_string(^const p).str() == sv("(1, 2)"));
  point zero = impl<point, default_value>::make();
  CHECK_EQ(zero.x, 0);

  [point; 3] pts = { point{ 1, 2 }, point{ 5, 0 }, point{ 1, 9 } };
  const point^ top = largest<point>(^const pts);
  CHECK_EQ(top->x, 5);

  std2::vector<point> two = twice(^const p);
  CHECK_EQ(two.size(), 2u);
  CHECK(two[1].equal::eq(^const p));

  // A type with no hash specialization is a key through hashable.
  std2::unordered_set<tag> seen{};
  CHECK(mut seen.insert(tag{ 1 }));
  CHECK(!mut seen.insert(tag{ 1 }));
  tag one{ 1 };
  tag other{ 2 };
  CHECK(seen.contains(^const one));
  CHECK(!seen.contains(^const other));
}

void strings() safe {
  std2::string s("hello");
  std2::string t = std2::clone(^const s);
  mut t.append(sv(" world"));
  CHECK(s.str() == sv("hello"));
  CHECK(t.str() == sv("hello world"));
  CHECK(s.equal::ne(^const t));
  CHECK(std2::compare(^const s, ^const t) == ordering::less);
  CHECK(impl<std2::string, default_value>::make().empty());
  CHECK(std2::display_string(^const t).str() == sv("hello world"));
  std2::string_view v = s.str();
  CHECK(impl<std2::string, hashable>::hash(^const s) ==
        impl<std2::string_view, hashable>::hash(^const v));
}

void owners() safe {
  std2::box<std2::string> b(std2::string("boxed"));
  std2::box<std2::string> c = std2::clone(^const b);
  mut c->append(sv("!"));
  CHECK((*b).str() == sv("boxed"));
  CHECK((*c).str() == sv("boxed!"));
  CHECK(b.equal::ne(^const c));
  CHECK(b.ordered::lt(^const c));
  CHECK(std2::display_string(^const c).str() == sv("boxed!"));
  std2::box<int> z = impl<std2::box<int>, default_value>::make();
  CHECK_EQ(*z, 0);

  std2::rc<int> r(5);
  std2::rc<int> r2 = std2::clone(^const r);
  CHECK_EQ(r.strong_count(), 2u);
  CHECK(r.equal::eq(^const r2));

  std2::arc<int> a(6);
  std2::arc<int> a2 = std2::clone(^const a);
  CHECK_EQ(a.strong_count(), 2u);
  CHECK(std2::display_string(^const a2).str() == sv("6"));
}

void sums() safe {
  std2::optional<std2::string> some = .some(std2::string("x"));
  std2::optional<std2::string> none = .none;
  std2::optional<std2::string> copy = std2::clone(^const some);
  CHECK(some.equal::eq(^const copy));
  CHECK(some.equal::ne(^const none));
  CHECK(none.equal::eq(^const none));
  CHECK(none.ordered::lt(^const some));
  CHECK(some.ordered::gt(^const none));
  CHECK(impl<std2::optional<std2::string>, hashable>::hash(^const some) !=
        impl<std2::optional<std2::string>, hashable>::hash(^const none));
  CHECK(impl<std2::optional<int>, default_value>::make().is_none());

  std2::expected<std2::string, int> ok = .ok(std2::string("fine"));
  std2::expected<std2::string, int> err = .err(2);
  std2::expected<std2::string, int> ok2 = std2::clone(^const ok);
  CHECK(ok.equal::eq(^const ok2));
  CHECK(ok.equal::ne(^const err));
  CHECK(std2::clone(^const err).err_or_panic() == 2);

  std2::pair<int, std2::string> p(1, std2::string("a"));
  std2::pair<int, std2::string> q(1, std2::string("b"));
  std2::pair<int, std2::string> p2 = std2::clone(^const p);
  CHECK(p.equal::eq(^const p2));
  CHECK(p.ordered::lt(^const q));
  CHECK(impl<std2::pair<int, std2::string>, hashable>::hash(^const p) !=
        impl<std2::pair<int, std2::string>, hashable>::hash(^const q));
  auto d = impl<std2::pair<int, std2::string>, default_value>::make();
  CHECK(d.first == 0 && d.second.empty());
}

void containers() safe {
  std2::vector<std2::string> v{};
  mut v.push_back(std2::string("a"));
  mut v.push_back(std2::string("b"));
  std2::vector<std2::string> w = std2::clone(^const v);
  CHECK(v.equal::eq(^const w));
  mut w.push_back(std2::string("c"));
  CHECK(v.equal::ne(^const w));
  CHECK(v.ordered::lt(^const w));
  CHECK_EQ(v.size(), 2u);
  CHECK(impl<std2::vector<std2::string>, hashable>::hash(^const v) !=
        impl<std2::vector<std2::string>, hashable>::hash(^const w));
  CHECK(impl<std2::vector<int>, default_value>::make().empty());

  // A vector of a type that has no operators at all.
  std2::vector<point> pts{};
  mut pts.push_back(point{ 1, 1 });
  std2::vector<point> pts2 = std2::clone(^const pts);
  CHECK(pts.equal::eq(^const pts2));

  // A vector as a hash key.
  std2::unordered_map<std2::vector<int>, int> by_vec{};
  std2::vector<int> key{};
  mut key.push_back(4);
  mut by_vec.insert(std2::clone(^const key), 40);
  CHECK_EQ(*by_vec.get(^const key).or_panic(), 40);

  std2::deque<int> d{};
  mut d.push_back(1);
  mut d.push_back(2);
  std2::deque<int> d2 = std2::clone(^const d);
  CHECK(d.equal::eq(^const d2));
  mut d2.push_back(3);
  CHECK(d.equal::ne(^const d2));

  std2::map<int, std2::string> m{};
  mut m.insert(1, std2::string("one"));
  mut m.insert(2, std2::string("two"));
  std2::map<int, std2::string> m2 = std2::clone(^const m);
  CHECK(m.equal::eq(^const m2));
  mut m2.insert(2, std2::string("zwei"));
  CHECK(m.equal::ne(^const m2));

  std2::set<int> s{};
  mut s.insert(3);
  mut s.insert(1);
  std2::set<int> s2 = std2::clone(^const s);
  CHECK(s.equal::eq(^const s2));
  mut s2.insert(9);
  CHECK(s.ordered::lt(^const s2));

  std2::unordered_map<int, std2::string> um{};
  for (int i = 0; i < 50; ++i) mut um.insert(i, std2::to_string(i));
  std2::unordered_map<int, std2::string> um2 = std2::clone(^const um);
  CHECK_EQ(um2.size(), 50u);
  CHECK(um.equal::eq(^const um2));
  mut um2.insert(7, std2::string("seven"));
  CHECK(um.equal::ne(^const um2));

  std2::unordered_set<int> us{};
  for (int i = 0; i < 50; ++i) mut us.insert(i * 3);
  std2::unordered_set<int> us2 = std2::clone(^const us);
  CHECK(us.equal::eq(^const us2));
  mut us2.insert(1);
  CHECK(us.equal::ne(^const us2));
}

void errors() safe {
  std2::parse_error e = std2::parse_error::overflow;
  CHECK(e.std2::error::message().str() == sv("number out of range"));
  auto short_time = std2::chrono::milliseconds(5);
  auto long_time = std2::chrono::seconds(5);
  CHECK(std2::compare(^const short_time, ^const long_time) == ordering::less);
}

// A shared borrow compares, orders, hashes and displays as its value, so
// containers of borrows compare by value and can be keyed by borrows.
void borrows() safe {
  int a = 1, b = 1, c = 2;
  const int^ pa = ^const a;
  const int^ pb = ^const b;
  const int^ pc = ^const c;
  CHECK(impl<const int^, equal>::eq(^const pa, ^const pb));
  CHECK(std2::compare(^const pa, ^const pc) == ordering::less);
  CHECK(impl<const int^, hashable>::hash(^const pa) == impl<int, hashable>::hash(^const b));
  CHECK(std2::display_string(^const pc).str() == sv("2"));

  std2::vector<const int^> v{};
  mut v.push_back(pa);
  std2::vector<const int^> w{};
  mut w.push_back(pb);
  CHECK(v == w);
  mut w.push_back(pc);
  CHECK(!(v == w));
  CHECK(std2::compare(^const v, ^const w) == ordering::less);

  std2::unordered_map<const int^, int> m{};
  mut m.insert(pa, 10);
  mut m.insert(pc, 20);
  CHECK(m.contains_key(^const pb));
  CHECK_EQ(m.size(), 2u);

  std2::map<const int^, int> o{};
  mut o.insert(pc, 2);
  mut o.insert(pa, 1);
  CHECK_EQ(*o.get(^const pb).or_panic(), 1);
}

void arrays_and_cells() safe {
  [std2::string; 2] names { std2::string("ab"), std2::string("cd") };
  [std2::string; 2] copy = std2::clone(^const names);
  mut copy[0].append(sv("!"));
  CHECK(names[0].str() == sv("ab"));
  CHECK(copy[0].str() == sv("ab!"));
  CHECK(copy[1].str() == sv("cd"));

  [int; 3] xs { 1, 2, 3 };
  [int; 3] ys = std2::clone(^const xs);
  CHECK(impl<[int; 3], equal>::eq(^const xs, ^const ys));

  std2::cell<int> c1(5);
  std2::cell<int> c2 = std2::clone(^const c1);
  c1.set(6);
  CHECK_EQ(c2.get(), 5);

  char32_t e = U'\u00e9';
  char32_t bad = 0xD800;
  CHECK(std2::display_string(^const e).str() == sv("\u00e9"));
  CHECK(std2::display_string(^const bad).str() == sv("\ufffd"));
}

int main() safe {
  borrows();
  arrays_and_cells();
  builtins();
  user_type();
  strings();
  owners();
  sums();
  containers();
  errors();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
