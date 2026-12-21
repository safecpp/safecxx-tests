// A type that implements equal, ordered and hashable, and has no operators
// at all, works as a vector element (==, <, contains, dedup), as the key of
// a map, a set and an unordered_map, in sort and the searches, and in a
// priority_queue. A type with only the operators keeps working.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

struct version {
  int major;
  int minor;
};

impl version : std2::equal {
  bool eq(const self^, const version^ rhs) safe override {
    return self->major == rhs->major && self->minor == rhs->minor;
  }
};
impl version : std2::ordered {
  std2::ordering cmp(const self^, const version^ rhs) safe override {
    if (self->major != rhs->major)
      return self->major < rhs->major ? std2::ordering::less : std2::ordering::greater;
    if (self->minor != rhs->minor)
      return self->minor < rhs->minor ? std2::ordering::less : std2::ordering::greater;
    return std2::ordering::equal;
  }
};
impl version : std2::hashable {
  std::size_t hash(const self^) safe override {
    return static_cast<std::size_t>(self->major * 1000 + self->minor);
  }
};

// Only the operators, no impls.
struct plain {
  int v;
  bool operator==(const self^, const plain^ rhs) safe { return self->v == rhs->v; }
  bool operator<(const self^, const plain^ rhs) safe { return self->v < rhs->v; }
};

std2::vector<version> versions() safe {
  std2::vector<version> v{};
  mut v.push_back(version{ 2, 1 });
  mut v.push_back(version{ 1, 9 });
  mut v.push_back(version{ 2, 0 });
  mut v.push_back(version{ 1, 9 });
  return rel v;
}

void sequences() safe {
  std2::vector<version> v = versions();
  version wanted{ 2, 0 };
  version missing{ 3, 0 };
  CHECK(v.contains(^const wanted));
  CHECK(!v.contains(^const missing));
  CHECK(std2::find(v.slice(), ^const wanted).or_panic() == 2u);

  std2::vector<version> w = versions();
  CHECK(v == w);
  mut w.push_back(version{ 0, 1 });
  CHECK(!(v == w));
  CHECK(v < w);

  std2::sort(mut v.slice());
  CHECK(v[0].major == 1 && v[0].minor == 9);
  CHECK(v[1].major == 1 && v[1].minor == 9);
  CHECK(v[2].major == 2 && v[2].minor == 0);
  CHECK(v[3].major == 2 && v[3].minor == 1);
  CHECK(std2::binary_search(v.slice(), ^const wanted));
  CHECK(!std2::binary_search(v.slice(), ^const missing));
  CHECK_EQ(std2::lower_bound(v.slice(), ^const wanted), 2u);
  CHECK_EQ(std2::upper_bound(v.slice(), ^const wanted), 3u);
  CHECK(std2::min_element(v.slice()).or_panic() == 0u);
  CHECK(std2::max_element(v.slice()).or_panic() == 3u);

  mut v.dedup();
  CHECK_EQ(v.size(), 3u);

  std2::vector<version> stable = versions();
  std2::stable_sort(mut stable.slice());
  CHECK(stable[3].minor == 1);
}

void keys() safe {
  std2::map<version, int> m{};
  mut m.insert(version{ 2, 0 }, 20);
  mut m.insert(version{ 1, 5 }, 15);
  mut m.insert(version{ 2, 0 }, 21);
  CHECK_EQ(m.size(), 2u);
  version k{ 2, 0 };
  CHECK_EQ(*m.get(^const k).or_panic(), 21);
  CHECK(m.first().or_panic().key.major == 1);

  std2::set<version> s{};
  CHECK(mut s.insert(version{ 3, 3 }));
  CHECK(!mut s.insert(version{ 3, 3 }));
  CHECK(mut s.insert(version{ 0, 1 }));
  version three{ 3, 3 };
  CHECK(s.contains(^const three));
  CHECK(s.first().or_panic().major == 0);

  std2::unordered_map<version, int> u{};
  mut u.insert(version{ 1, 1 }, 11);
  mut u.insert(version{ 1, 1 }, 12);
  mut u.insert(version{ 4, 2 }, 42);
  CHECK_EQ(u.size(), 2u);
  version one{ 1, 1 };
  CHECK_EQ(*u.get(^const one).or_panic(), 12);

  std2::priority_queue<version> q{};
  mut q.push(version{ 1, 0 });
  mut q.push(version{ 5, 2 });
  mut q.push(version{ 3, 0 });
  CHECK(mut q.pop().or_panic().major == 5);
  CHECK(mut q.pop().or_panic().major == 3);
}

void operators_only() safe {
  std2::vector<plain> v{};
  mut v.push_back(plain{ 3 });
  mut v.push_back(plain{ 1 });
  std2::sort(mut v.slice());
  CHECK_EQ(v[0].v, 1);
  plain three{ 3 };
  CHECK(v.contains(^const three));
  std2::set<plain> s{};
  mut s.insert(plain{ 2 });
  CHECK(!mut s.insert(plain{ 2 }));
}

int main() safe {
  sequences();
  keys();
  operators_only();
  return 0;
}
