#include "shapes.h"
#feature on safety

// With PORTED_DOT, dot comes from the Rust port through the kit's forwarder.
#ifndef PORTED_DOT
int dot(const Point^ a, const Point^ b) safe { return a->x * b->x + a->y * b->y; }
#endif
void bump(Point^ p) safe { p->x = p->x + 1; }
int area(Rect r) safe { return (r.max.x - r.min.x) * (r.max.y - r.min.y); }
auto first/(a)(const int^/a x, const int^ y) safe -> const int^/a { return x; }

int sum(const [int; dyn]^ s) safe {
  int t = 0;
  for (unsigned long i = 0; i < (*s)~length; ++i) t = t + (*s)[i];
  return t;
}

void fill(int v, [int; dyn]^ s) safe {
  for (unsigned long i = 0; i < (*s)~length; ++i) (*s)[i] = v;
}

unsigned checksum(const [unsigned char; dyn]^ bytes) safe {
  unsigned t = 0;
  for (unsigned long i = 0; i < (*bytes)~length; ++i) t = t * 31 + (*bytes)[i];
  return t;
}

void xor_bytes(unsigned char key, [unsigned char; dyn]^ s) safe {
  for (unsigned long i = 0; i < (*s)~length; ++i) (*s)[i] = (*s)[i] ^ key;
}

void divmod(int a, int b, int^ quotient) safe { *quotient = a / b; }
double scale(double x, float by) safe { return x * by; }

void Counter::inc(self^) safe { self->n = self->n + 1; }
int Counter::get(const self^) safe { return self->n; }

int Bag::count(const self^) safe { return (int)self->items.size(); }
int bag_total(const Bag^ bag) safe { return bag->count(); }

// With PORTED_SQUARES, squares comes from the Rust port.
#ifndef PORTED_SQUARES
std2::vector<int> squares(int n) safe {
  std2::vector<int> v {};
  for (int i = 0; i < n; ++i) mut v.push_back(i * i);
  return v;
}
#endif

std2::vector<unsigned char> ramp(int n) safe {
  std2::vector<unsigned char> v {};
  for (int i = 0; i < n; ++i) mut v.push_back((unsigned char)i);
  return v;
}

int total(std2::vector<int> v) safe {
  const [int; dyn]^ s = v.slice();
  int t = 0;
  for (unsigned long i = 0; i < (*s)~length; ++i) t = t + (*s)[i];
  return t;
}

int total_ref(const std2::vector<int>^ v) safe {
  return (int)v->size();
}

std2::vector<Point> corners(Rect r) safe {
  std2::vector<Point> v {};
  mut v.push_back(r.min);
  mut v.push_back(r.max);
  return v;
}

std2::string greet(std2::string_view name) safe { return std2::string(name); }
int length(std2::string s) safe { return (int)s.size(); }
std2::box<Point> boxed(int x) safe { return std2::box<Point>(Point { x, x * 2 }); }
int unbox(std2::box<Point> b) safe { return (*b).x + (*b).y; }

std2::optional<int> half(int x) safe {
  if (x % 2 == 0) return .some(x / 2);
  return .none;
}

int or_zero(std2::optional<Point> p) safe {
  return match(p) -> int {
    .some(q) => q.x + q.y;
    .none => 0;
  };
}

int shape_area(Shape s) safe {
  return match(s) -> int {
    .empty => 0;
    .circle(r) => 3 * r * r;
    .rect(r) => (r.max.x - r.min.x) * (r.max.y - r.min.y);
  };
}

std2::expected<int, std2::string> digit(int c) safe {
  if (c >= '0' && c <= '9') return .ok(c - '0');
  return .err(std2::string("not a digit"));
}

// With PORTED_APPEND_SQUARES, append_squares comes from the Rust port.
#ifndef PORTED_APPEND_SQUARES
void append_squares(int n, std2::vector<int>^ v) safe {
  for (int i = 0; i < n; ++i) mut v.push_back(i * i);
}
#endif

std2::vector<std2::string> words() safe {
  std2::vector<std2::string> v {};
  mut v.push_back(std2::string("deep"));
  mut v.push_back(std2::string("values"));
  return v;
}

// With PORTED_COUNT_DISTINCT, count_distinct comes from the Rust port.
#ifndef PORTED_COUNT_DISTINCT
int count_distinct(const [int; dyn]^ s, Scratch^ scratch) safe {
  mut scratch->slots.clear();
  for (int k = 0; k < 16; ++k) mut scratch->slots.push_back(0);
  int n = 0;
  for (unsigned long i = 0; i < (*s)~length; ++i) {
    unsigned long h = (unsigned long)((*s)[i] & 15);
    if (scratch->slots[h] == 0) {
      n = n + 1;
      mut scratch->slots[h] = 1;
    }
  }
  return n;
}
#endif
