// Differential fuzz driver: std2::map, unordered_map, set and unordered_set
// against std::map and std::set. One sequence of operations is applied to
// all of them, so the ordered and the hashed containers are also checked
// against each other.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 3000 | FileCheck %s
// CHECK: fuzz ok: 3000 inputs

#include "Inputs/fuzz.h"
#include "Inputs/std-side.h"
#include <cstring>
#include <iterator>
#include <map>
#include <set>
#include <string>

#feature on safety
#include <std2.h>

static int value_or(std2::optional<const int^> v, int fallback) safe {
  return match(v) -> int { .some(x) => *x; .none => fallback; };
}

static int taken_or(std2::optional<int> v, int fallback) safe {
  return match(v) -> int { .some(x) => x; .none => fallback; };
}

// A key from a small range, so that repeats are common, or now and then from
// a wide one, so that the hash table sees scattered values.
static int key(FuzzInput& in) {
  unsigned b = mut in.byte();
  if (b < 240) return static_cast<int>(b % 48);
  return static_cast<int>(mut in.below(60000)) * 7919 - 100000;
}

static void ints(FuzzInput& in) {
  std2::map<int, int> ordered{};
  std2::unordered_map<int, int> hashed{};
  std2::set<int> keys{};
  std2::unordered_set<int> hashed_keys{};
  std::map<int, int> model;
  while (!in.done()) {
    switch (mut in.byte() % 10) {
    case 0: case 1: case 2: case 3: {
      int k = key(mut in);
      int v = mut in.value();
      auto found = model.find(k);
      int old = found == model.end() ? -99 : found->second;
      FUZZ_CHECK(taken_or(mut ordered.insert(k, v), -99) == old);
      FUZZ_CHECK(taken_or(mut hashed.insert(k, v), -99) == old);
      FUZZ_CHECK(mut keys.insert(k) == (old == -99));
      FUZZ_CHECK(mut hashed_keys.insert(k) == (old == -99));
      fz::assign(mut model, k, v);
      break;
    }
    case 4: case 5: {
      int k = key(mut in);
      auto found = model.find(k);
      int old = found == model.end() ? -99 : found->second;
      FUZZ_CHECK(taken_or(mut ordered.remove(k), -99) == old);
      FUZZ_CHECK(taken_or(mut hashed.remove(k), -99) == old);
      FUZZ_CHECK(mut keys.remove(k) == (old != -99));
      FUZZ_CHECK(mut hashed_keys.remove(k) == (old != -99));
      fz::erase_key(mut model, k);
      break;
    }
    case 6: {
      int k = key(mut in);
      int v = mut in.value();
      bool present = model.count(k) != 0;
      match(mut ordered.get_mut(k)) { .some(p) => void(*p = v); .none => void(); };
      match(mut hashed.get_mut(k)) { .some(p) => void(*p = v); .none => void(); };
      if (present) fz::assign(mut model, k, v);
      break;
    }
    case 7: {
      if ((mut in.byte() & 15) == 0) {
        mut ordered.clear();
        mut hashed.clear();
        mut keys.clear();
        mut hashed_keys.clear();
        fz::clear(mut model);
      }
      break;
    }
    case 8: {
      // Copies are equal in content and independent.
      std2::unordered_map<int, int> c = cpy hashed;
      std2::set<int> ks = cpy keys;
      FUZZ_CHECK(c.size() == hashed.size());
      FUZZ_CHECK(ks == keys);
      mut c.insert(123456, 1);
      mut ks.insert(123456);
      FUZZ_CHECK(hashed.size() == model.size());
      FUZZ_CHECK(keys.size() == model.size());
      break;
    }
    case 9: {
      // Add one to every value through for_each, and give the hashed map
      // room for more.
      mut ordered.for_each([](const int^ k, int^ v) safe { *v += 1; });
      std::size_t want = hashed.size() + mut in.below(40);
      mut hashed.reserve(want);
      FUZZ_CHECK(hashed.bucket_count() >= want);
      for (const auto& entry : model) {
        int k = entry.first;
        match(mut hashed.get_mut(k)) { .some(p) => void(*p += 1); .none => void(); };
      }
      for (const auto& entry : model) {
        int k = entry.first;
        fz::assign(mut model, k, entry.second + 1);
      }
      break;
    }
    default:
      break;
    }

    // The ends of the ordered map and the positions around a key.
    FUZZ_CHECK(ordered.first().is_some() == !model.empty());
    FUZZ_CHECK(ordered.last().is_some() == !model.empty());
    if (!model.empty()) {
      FUZZ_CHECK(ordered.first().or_panic()->key == model.begin()->first);
      FUZZ_CHECK(ordered.last().or_panic()->key == model.rbegin()->first);
    }
    {
      int bound = key(mut in);
      FUZZ_CHECK(ordered.lower_bound(bound) ==
                 static_cast<std::size_t>(std::distance(model.begin(), model.lower_bound(bound))));
      FUZZ_CHECK(ordered.upper_bound(bound) ==
                 static_cast<std::size_t>(std::distance(model.begin(), model.upper_bound(bound))));
    }

    // The hashed set's iteration visits each key once.
    {
      std::size_t seen_keys = 0;
      auto ks = hashed_keys.iter();
      for (;;) {
        auto k = mut ks.next();
        if (k.is_none()) break;
        FUZZ_CHECK(model.count(*(rel k).or_panic()) == 1);
        ++seen_keys;
      }
      FUZZ_CHECK(seen_keys == model.size());
    }

    // Lookups agree for a probed key, present or not.
    int probe = key(mut in);
    auto found = model.find(probe);
    int want = found == model.end() ? -99 : found->second;
    FUZZ_CHECK(value_or(ordered.get(probe), -99) == want);
    FUZZ_CHECK(value_or(hashed.get(probe), -99) == want);
    FUZZ_CHECK(ordered.contains_key(probe) == (want != -99));
    FUZZ_CHECK(hashed.contains_key(probe) == (want != -99));
    FUZZ_CHECK(keys.contains(probe) == (want != -99));
    FUZZ_CHECK(hashed_keys.contains(probe) == (want != -99));

    FUZZ_CHECK(ordered.size() == model.size());
    FUZZ_CHECK(hashed.size() == model.size());
    FUZZ_CHECK(keys.size() == model.size());
    FUZZ_CHECK(hashed_keys.size() == model.size());
    FUZZ_CHECK(ordered.empty() == model.empty());
    FUZZ_CHECK(hashed.empty() == model.empty());

    // The ordered containers hold the model's entries in its order.
    std::size_t i = 0;
    for (const auto& entry : model) {
      FUZZ_CHECK(ordered.entries()[i].key == entry.first);
      FUZZ_CHECK(ordered.entries()[i].value == entry.second);
      FUZZ_CHECK(keys.slice()[i] == entry.first);
      ++i;
    }

    // The hashed map's iteration visits each entry once.
    std::size_t seen = 0;
    auto it = hashed.iter();
    for (;;) {
      auto e = mut it.next();
      if (e.is_none()) break;
      const std2::map_entry<int, int>^ entry = (rel e).or_panic();
      auto in_model = model.find(entry->key);
      FUZZ_CHECK(in_model != model.end());
      FUZZ_CHECK(in_model->second == entry->value);
      ++seen;
    }
    FUZZ_CHECK(seen == model.size());
  }
}

static std2::string text(unsigned n) {
  std2::string s{};
  for (unsigned i = 0; i <= n % 5; ++i) mut s.push(U'a' + (n / 5 + i) % 3);
  return rel s;
}

// String keys: owned keys and values are relocated by rehashing and
// dropped by replacement and removal.
static void strings(FuzzInput& in) {
  std2::unordered_map<std2::string, std2::string> hashed{};
  std2::map<std2::string, std2::string> ordered{};
  std::map<std::string, std::string> model;
  while (!in.done()) {
    unsigned op = mut in.byte() % 4;
    std2::string k = text(mut in.byte());
    std::string mk(k.data(), k.size());
    if (op < 2) {
      std2::string v = text(mut in.byte());
      fz::assign(mut model, mk, std::string(v.data(), v.size()));
      mut ordered.insert(cpy k, cpy v);
      mut hashed.insert(rel k, rel v);
    } else if (op == 2) {
      bool present = model.count(mk) != 0;
      FUZZ_CHECK(mut hashed.remove(k).is_some() == present);
      FUZZ_CHECK(mut ordered.remove(k).is_some() == present);
      fz::erase_key(mut model, mk);
    } else {
      auto found = model.find(mk);
      auto got = hashed.get(k);
      FUZZ_CHECK(got.is_some() == (found != model.end()));
      if (found != model.end()) {
        const std2::string^ v = (rel got).or_panic();
        FUZZ_CHECK(v.size() == found->second.size());
        FUZZ_CHECK(std::memcmp(v.data(), found->second.data(), v.size()) == 0);
      }
    }
    FUZZ_CHECK(hashed.size() == model.size());
    FUZZ_CHECK(ordered.size() == model.size());
  }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  if (mut in.byte() & 1)
    ints(mut in);
  else
    strings(mut in);
  return 0;
}
