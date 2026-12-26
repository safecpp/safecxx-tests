// Shared by the tests of std2::map and std2::set: an entry by its position
// in key order, and the position a lower or upper bound stands for.
#ifndef SAFECXX_TEST_STD2_UNIT_ORDERED_H
#define SAFECXX_TEST_STD2_UNIT_ORDERED_H

#include "check.h"

#feature on safety

namespace unit {

template<class K, class V, class Less>
const std2::map_entry<K, V>^ nth(const std2::map<K, V, Less>^ m, std::size_t i) safe {
  auto it = m.iter();
  for (; i > 0; --i) mut it.next();
  return (mut it.next()).or_panic();
}

template<class K, class Less>
const K^ nth(const std2::set<K, Less>^ s, std::size_t i) safe {
  auto it = s.iter();
  for (; i > 0; --i) mut it.next();
  return (mut it.next()).or_panic();
}

// How many items the iterator has left.
template<class It>
std::size_t left(It it) safe {
  std::size_t n = 0;
  while ((mut it.next()).is_some()) ++n;
  return n;
}

template<class C, class K>
std::size_t lower(const C^ c, const K^ key) safe {
  return c.size() - left(c.lower_bound(key));
}

template<class C, class K>
std::size_t upper(const C^ c, const K^ key) safe {
  return c.size() - left(c.upper_bound(key));
}

} // namespace unit

#endif
