// Stage 2 of the C migration fixture: Inputs/intbuf.c as Safe C++, with
// every function safe. Each C pointer has been given the one meaning it had
// in the C code; see ../README.md for the table.
#feature on safety
#include <std2.h>

enum class order { ascending, descending };

// C: struct intbuf { int *data; size_t len; size_t cap; }. An owning
// pointer with its length and capacity is a vector.
struct intbuf {
  std2::vector<int> data;

  // C: intbuf_new and intbuf_free. The object is a value; it is freed when
  // it goes out of scope, once.
  intbuf() safe : data() { }
};

// C: int intbuf_push(struct intbuf *b, int v). b is changed and not kept, so
// it is a mutable borrow. The error return is gone: running out of memory
// panics.
inline void intbuf_push(intbuf^ b, int v) safe {
  mut b->data.push_back(v);
}

// C: long sum(const int *p, size_t n). A pointer with a count is a slice.
inline long sum(const [int; dyn]^ p) safe {
  long total = 0;
  for (std::size_t i = 0; i < (*p)~length; ++i)
    total += p[i];
  return total;
}

// C: int *intbuf_max(struct intbuf *b), NULL when empty, "valid until the
// next intbuf_push". A nullable pointer into the argument is an optional
// borrow, and the comment's rule is the borrow's lifetime, which the
// compiler now enforces.
inline std2::optional<int^> intbuf_max(intbuf^ b) safe {
  std::size_t n = b->data.size();
  if (n == 0) return .none;
  std::size_t best = 0;
  for (std::size_t i = 1; i < n; ++i)
    if (b->data[i] > b->data[best]) best = i;
  return .some(^(^b->data)[best]);
}

// C: int intbuf_range(const struct intbuf *b, int *lo, int *hi). The
// out-parameters point at one int each that the caller owns: mutable
// borrows.
inline bool intbuf_range(const intbuf^ b, int^ lo, int^ hi) safe {
  if (b->data.empty()) return false;
  *lo = b->data[0];
  *hi = b->data[0];
  for (std::size_t i = 1; i < b->data.size(); ++i) {
    if (b->data[i] < *lo) *lo = b->data[i];
    if (b->data[i] > *hi) *hi = b->data[i];
  }
  return true;
}

// C: void intbuf_each(const struct intbuf *b, void (*fn)(int, void *),
// void *ctx). The void* is "whatever the callback expects": a type
// parameter, passed as a mutable borrow. The callback must be callable from
// safe code.
template<class C, class F>
void intbuf_each(const intbuf^ b, F fn, C^ ctx) safe
requires requires(F f, C^ c) { requires safe(f(0, c)); }
{
  for (std::size_t i = 0; i < b->data.size(); ++i)
    fn(b->data[i], ctx);
}

// C: void intbuf_sort(struct intbuf *b, enum order o), with qsort and two
// comparison functions over const void*.
inline void intbuf_sort(intbuf^ b, order o) safe {
  if (o == order::ascending)
    std2::sort(mut b->data.slice());
  else
    std2::sort(mut b->data.slice(), [](const int^ x, const int^ y) safe { return *y < *x; });
}

inline void count_even(int v, int^ count) safe {
  if (v % 2 == 0)
    ++*count;
}
