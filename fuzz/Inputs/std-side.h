// The std half of the differential fuzz drivers: each operation a driver
// applies to a std2 type, applied to the std container. This header is
// ordinary C++ (no '#feature on safety'), so it uses iterators and mutable
// references freely; the drivers call these with 'mut container'.
#ifndef SAFECXX_TEST_FUZZ_STD_SIDE_H
#define SAFECXX_TEST_FUZZ_STD_SIDE_H

#include <algorithm>
#include <cstddef>
#include <utility>

namespace fz {

template <class C> void sort(C &c) { std::sort(c.begin(), c.end()); }

template <class C> void sort_descending(C &c) {
  std::sort(c.begin(), c.end(),
            [](const auto &a, const auto &b) { return b < a; });
}

template <class C> void reverse(C &c) { std::reverse(c.begin(), c.end()); }

template <class C, class T> void fill(C &c, const T &x) {
  std::fill(c.begin(), c.end(), x);
}

template <class C, class T> void push_back(C &c, T x) {
  c.push_back(std::move(x));
}

template <class C, class T> void push_front(C &c, T x) {
  c.push_front(std::move(x));
}

template <class C> void pop_back(C &c) { c.pop_back(); }
template <class C> void pop_front(C &c) { c.pop_front(); }
template <class C> void clear(C &c) { c.clear(); }

template <class C, class T> void insert_at(C &c, std::size_t i, T x) {
  c.insert(c.begin() + i, std::move(x));
}

template <class C> void erase_at(C &c, std::size_t i) {
  c.erase(c.begin() + i);
}

template <class C, class T> void set_at(C &c, std::size_t i, T x) {
  c[i] = std::move(x);
}

template <class C> void swap_at(C &c, std::size_t i, std::size_t j) {
  std::swap(c[i], c[j]);
}

template <class C> void shrink_to(C &c, std::size_t n) {
  if (n < c.size())
    c.erase(c.begin() + n, c.end());
}

template <class C, class T> void resize(C &c, std::size_t n, const T &x) {
  c.resize(n, x);
}

// Appends a copy of the container to itself.
template <class C> void append_self(C &c) {
  C d = c;
  c.insert(c.end(), d.begin(), d.end());
}

// Copies the first h elements over the h elements that follow them.
template <class C> void copy_first_half(C &c, std::size_t h) {
  for (std::size_t i = 0; i < h; ++i)
    c[h + i] = c[i];
}

// The position of the first element equal to x, or -1.
template <class C, class T> long find_index(const C &c, const T &x) {
  auto it = std::find(c.begin(), c.end(), x);
  return it == c.end() ? -1 : static_cast<long>(it - c.begin());
}

template <class C, class T>
std::size_t lower_bound_index(const C &c, const T &x) {
  return static_cast<std::size_t>(std::lower_bound(c.begin(), c.end(), x) -
                                  c.begin());
}

template <class C, class T> bool binary_search(const C &c, const T &x) {
  return std::binary_search(c.begin(), c.end(), x);
}

template <class C> void erase_span(C &c, std::size_t first, std::size_t last) {
  c.erase(c.begin() + first, c.begin() + last);
}

template <class C>
void insert_span(C &c, std::size_t i, const C &other) {
  c.insert(c.begin() + i, other.begin(), other.end());
}

template <class C> void shrink_to_fit(C &c) { c.shrink_to_fit(); }

template <class C, class T> void erase_value(C &c, const T &x) {
  c.erase(std::remove(c.begin(), c.end(), x), c.end());
}

template <class C> void unique(C &c) {
  c.erase(std::unique(c.begin(), c.end()), c.end());
}

// A stable sort of pairs by their first member only.
template <class C> void stable_sort_by_first(C &c) {
  std::stable_sort(c.begin(), c.end(), [](const auto &a, const auto &b) {
    return a.first < b.first;
  });
}

template <class C> void rotate(C &c, std::size_t mid) {
  std::rotate(c.begin(), c.begin() + mid, c.end());
}

// The position of the first smallest and first largest element, or -1.
template <class C> long min_index(const C &c) {
  return c.empty() ? -1 : static_cast<long>(std::min_element(c.begin(), c.end()) - c.begin());
}

template <class C> long max_index(const C &c) {
  return c.empty() ? -1 : static_cast<long>(std::max_element(c.begin(), c.end()) - c.begin());
}

template <class C, class T>
std::size_t upper_bound_index(const C &c, const T &x) {
  return static_cast<std::size_t>(std::upper_bound(c.begin(), c.end(), x) -
                                  c.begin());
}

template <class C, class T> std::size_t count_less(const C &c, const T &x) {
  return static_cast<std::size_t>(
      std::count_if(c.begin(), c.end(), [&](const auto &e) { return e < x; }));
}

// Heap operations on a std::priority_queue.
template <class Q, class T> void heap_push(Q &q, T x) { q.push(std::move(x)); }
template <class Q> void heap_pop(Q &q) { q.pop(); }

// String operations.
template <class S>
void replace_text(S &s, std::size_t pos, std::size_t n, const char *p,
                  std::size_t len) {
  s.replace(pos, n, p, len);
}

template <class S> void ascii_upper(S &s) {
  for (auto &c : s)
    if (c >= 'a' && c <= 'z')
      c = static_cast<char>(c - 'a' + 'A');
}

template <class S> void ascii_lower(S &s) {
  for (auto &c : s)
    if (c >= 'A' && c <= 'Z')
      c = static_cast<char>(c - 'A' + 'a');
}

template <class S> void append_text(S &s, const char *p, std::size_t n) {
  s.append(p, n);
}

template <class S>
void insert_text(S &s, std::size_t pos, const char *p, std::size_t n) {
  s.insert(pos, p, n);
}

template <class S> void erase_range(S &s, std::size_t pos, std::size_t n) {
  s.erase(pos, n);
}

// Map and set operations.
template <class M, class K, class V> void assign(M &m, const K &k, V v) {
  m[k] = std::move(v);
}

template <class M, class K> bool erase_key(M &m, const K &k) {
  return m.erase(k) != 0;
}

template <class S, class K> bool insert_key(S &s, const K &k) {
  return s.insert(k).second;
}

} // namespace fz

#endif // SAFECXX_TEST_FUZZ_STD_SIDE_H
