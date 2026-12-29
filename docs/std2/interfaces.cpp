// The examples of spec/std2-guide/interfaces.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: calling
void calling() safe {
  string a("text");
  string b = a.cloneable::clone();
  assert(a.equal::eq(b));

  int n = 5;
  assert((impl<int, cloneable>::clone(n) == 5));
}

// example: generic setup
// The largest element of a slice, for any type with an order.
template<ordered T>
const T^ largest/(a)(const [T; dyn]^/a s) safe {
  std::size_t best = 0;
  for (std::size_t i = 1; i < (*s)~length; ++i)
    if (impl<T, ordered>::gt(^const s[i], ^const s[best]))
      best = i;
  return ^const s[best];
}

// example: generic
void generic() safe {
  vector<int> v = {3, 9, 4};
  assert(*largest(v.slice()) == 9);
  static_assert(impl<int, ordered>);
  static_assert(!impl<double, ordered>);  // so largest doesn't take doubles
}

// example: class template setup
template<class T>
struct labelled {
  string label;
  T value;
};

template<equal T>
impl labelled<T> : equal {
  bool eq(const self^, const labelled<T>^ rhs) safe override {
    return self->label == rhs->label &&
           impl<T, equal>::eq(^const self->value, ^const rhs->value);
  }
};

// example: class template
void class_template() safe {
  labelled<int> a{string("width"), 3};
  labelled<int> b{string("width"), 4};
  assert(a.equal::ne(b));
  static_assert(impl<labelled<int>, equal>);
}

// example: cloneable
void use_cloneable() safe {
  vector<string> names = {string("Ada"), string("Grace")};
  vector<string> copy = names.cloneable::clone();
  mut copy[0].append("!");
  assert(names[0] == "Ada" && copy[0] == "Ada!");
}

// example: cloneable impl setup
struct document {
  string title;
  int pages;
};

impl document : cloneable {
  document clone(const self^) safe override {
    return document{self->title.cloneable::clone(), self->pages};
  }
};

// example: cloneable impl
void implement_cloneable() safe {
  vector<document> all;
  mut all.push_back(document{string("Report"), 12});
  vector<document> copy = clone(all);  // calls document's clone
  assert(copy[0].title == "Report" && copy[0].pages == 12);
}

// example: equal
void use_equal() safe {
  optional<int> a = .some(3);
  optional<int> b = .none;
  assert(a.equal::eq(a));
  assert(a.equal::ne(b));
}

// example: equal impl setup
struct point {
  int x;
  int y;
};

impl point : equal {
  bool eq(const self^, const point^ rhs) safe override {
    return self->x == rhs->x && self->y == rhs->y;
  }
};

// example: equal impl
void implement_equal() safe {
  vector<point> path = {point{1, 2}, point{3, 4}};
  assert(path.contains(point{3, 4}));
  assert(!path.contains(point{4, 3}));
}

// example: ordered
void use_ordered() safe {
  string a("ant");
  string b("bee");
  assert(a.ordered::cmp(b) == ordering::less);
  assert(a.ordered::lt(b) && a.ordered::le(b));
  assert(b.ordered::gt(a) && b.ordered::ge(a));
}

// example: ordered impl setup
struct release {
  int year;
  int number;
};

impl release : ordered {
  ordering cmp(const self^, const release^ rhs) safe override {
    ordering by_year = compare(self->year, rhs->year);
    if (by_year != ordering::equal) return by_year;
    return compare(self->number, rhs->number);
  }
};

// example: ordered impl
void implement_ordered() safe {
  vector<release> all = {release{2026, 2}, release{2025, 7}, release{2026, 1}};
  sort(mut all.slice());
  assert(all[0].year == 2025);
  assert(all[1].number == 1 && all[2].number == 2);
}

// example: ordering
void use_ordering() safe {
  assert(compare(1, 2) == ordering::less);
  assert(compare(2, 2) == ordering::equal);
  assert(compare(3, 2) == ordering::greater);
}

// example: hashable
void use_hashable() safe {
  vector<int> a = {1, 2};
  vector<int> b = {1, 2};
  assert(a.hashable::hash() == b.hashable::hash());
}

// example: hashable impl setup
struct square {
  char column;
  int row;
};

impl square : equal {
  bool eq(const self^, const square^ rhs) safe override {
    return self->column == rhs->column && self->row == rhs->row;
  }
};

impl square : hashable {
  std::size_t hash(const self^) safe override {
    return impl<(char, int), hashable>::hash((self->column, self->row));
  }
};

// example: hashable impl
void implement_hashable() safe {
  unordered_map<square, string> pieces;
  mut pieces.insert(square{'e', 1}, string("king"));
  assert(pieces[square{'e', 1}] == "king");
  assert(!pieces.contains_key(square{'e', 2}));
}

// example: display
void use_display() safe {
  vector<int> v = {1, 2, 3};
  string out("v = ");
  v.display::fmt(^out);
  assert(out == "v = [1, 2, 3]");
  assert(format("v = {}", v) == "v = [1, 2, 3]");
}

// example: display impl setup
struct size_in_pixels {
  int width;
  int height;
};

impl size_in_pixels : display {
  void fmt(const self^, string^ out) safe override {
    out.append(format("{} x {}", self->width, self->height));
  }
};

// example: display impl
void implement_display() safe {
  size_in_pixels s{640, 480};
  assert(format("size: {}", s) == "size: 640 x 480");
}

// example: display try_fmt setup
struct size_in_points {
  int width;
  int height;
};

impl size_in_points : display {
  void fmt(const self^, string^ out) safe override {
    if (!impl<size_in_points, display>::try_fmt(self, out))
      panic("memory allocation failed");
  }
  bool try_fmt(const self^, string^ out) safe override {
    return impl<int, display>::try_fmt(^const self->width, ^*out) &&
           out.try_append(" x ") &&
           impl<int, display>::try_fmt(^const self->height, ^*out);
  }
};

// example: display try_fmt
void implement_try_fmt() safe {
  size_in_points s{640, 480};
  assert(format("size: {}", s) == "size: 640 x 480");
  match (try_format("size: {}", s)) {
    .some(text) => assert(text == "size: 640 x 480");
    .none       => assert(s.width == 640);  // no memory: reported, not a panic
  };
}

// example: try_display_string
void use_try_display_string() safe {
  vector<int> v = {1, 2};
  assert(try_display_string(^const v).or_panic() == "[1, 2]");
}

// example: default_value
void use_default_value() safe {
  assert((impl<int, default_value>::make() == 0));
  assert((impl<string, default_value>::make().empty()));
  assert((impl<optional<int>, default_value>::make().is_none()));
}

// example: default_value impl setup
struct settings {
  int columns;
  bool wrap;
};

impl settings : default_value {
  static settings make() safe override { return settings{80, true}; }
};

template<default_value T>
T value_or_default(optional<T> value) safe {
  return match (rel value) -> T {
    .some(v) => rel v;
    .none => impl<T, default_value>::make();
  };
}

// example: default_value impl
void implement_default_value() safe {
  settings s = value_or_default<settings>(.none);
  assert(s.columns == 80 && s.wrap);
}

// example: error
void use_error() safe {
  parse_error e = parse<int>("99999999999").err_or_panic();
  assert(e.error::message() == "number out of range");
}

// example: error impl setup
struct bad_line {
  int line;
};

impl bad_line : error {
  string message(const self^) safe override {
    return format("line {} can't be read", self->line);
  }
};

expected<int, box<dyn error>> read_total(bool good) safe {
  if (!good) return .err(box<dyn error>(bad_line{7}));
  return .ok(100);
}

// example: error impl
void implement_error() safe {
  assert(read_total(true).or_panic() == 100);
  box<dyn error> e = read_total(false).err_or_panic();
  assert(e->message() == "line 7 can't be read");
}

// example: clone
void use_clone() safe {
  vector<int> v = {1, 2};
  vector<int> copy = clone(v);
  mut copy.push_back(3);
  assert(v.size() == 2 && copy.size() == 3);
}

// example: compare
void use_compare() safe {
  assert(compare(string("ant"), string("bee")) == ordering::less);
}

// example: display_string
void use_display_string() safe {
  string s = display_string(42);
  assert(s == "42");
}
// end

int main() {
  calling(); generic(); class_template(); use_cloneable(); implement_cloneable();
  use_equal(); implement_equal(); use_ordered(); implement_ordered(); use_ordering();
  use_hashable(); implement_hashable(); use_display(); implement_display();
  implement_try_fmt(); use_try_display_string();
  use_default_value(); implement_default_value(); use_error(); implement_error();
  use_clone(); use_compare(); use_display_string();
}
