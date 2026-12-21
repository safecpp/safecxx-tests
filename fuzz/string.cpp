// Differential fuzz driver: std2::string and string_view against
// std::string. The text mixes ASCII with a two-byte character, so cuts can
// land inside a character: the driver checks is_char_boundary against the
// UTF-8 rule and only cuts where it is true (elsewhere std2 panics, which
// the lit tests cover).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 3000 | FileCheck %s
// CHECK: fuzz ok: 3000 inputs

#include "Inputs/fuzz.h"
#include "Inputs/std-side.h"
#include <cstring>
#include <string>

#feature on safety
#include <std2.h>

static bool same(std2::string_view a, const std::string& b) {
  return a.size() == b.size() && (b.empty() || std::memcmp(a.data(), b.data(), b.size()) == 0);
}

// A short piece of text chosen by the input: letters, the separators the
// driver splits and trims on, and "é".
static std2::string piece(FuzzInput& in) {
  static const char alphabet[] = "ab, \t";
  std2::string s{};
  unsigned n = mut in.byte() % 6;
  for (unsigned i = 0; i < n; ++i) {
    unsigned c = mut in.byte() % 7;
    if (c < 5) mut s.push(static_cast<char32_t>(alphabet[c]));
    else if (c == 5) mut s.push(U'é');
    else mut s.push(U'\n');
  }
  return rel s;
}

static bool boundary(const std::string& b, std::size_t i) {
  if (i >= b.size()) return i == b.size();
  return (static_cast<unsigned char>(b[i]) & 0xc0) != 0x80;
}

static bool space(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  std2::string a{};
  std::string b;
  while (!in.done()) {
    switch (mut in.byte() % 22) {
    case 0: case 1: {
      std2::string p = piece(mut in);
      mut a += p.str();
      fz::append_text(mut b, p.data(), p.size());
      break;
    }
    case 2: {
      std::size_t pos = mut in.below(b.size() + 1);
      std2::string p = piece(mut in);
      FUZZ_CHECK(a.str().is_char_boundary(pos) == boundary(b, pos));
      if (!boundary(b, pos)) break;
      mut a.insert(pos, p.str());
      fz::insert_text(mut b, pos, p.data(), p.size());
      break;
    }
    case 3: {
      std::size_t pos = mut in.below(b.size() + 1);
      std::size_t n = mut in.below(8);
      std::size_t len = n < b.size() - pos ? n : b.size() - pos;
      if (!boundary(b, pos) || !boundary(b, pos + len)) break;
      // Sometimes with the default length, which erases to the end.
      if (pos + len == b.size() && (n & 1)) mut a.erase(pos);
      else mut a.erase(pos, n);
      fz::erase_range(mut b, pos, n);
      break;
    }
    case 4: {
      std::size_t pos = mut in.below(b.size() + 1);
      std::size_t n = mut in.below(10);
      std::size_t len = n < b.size() - pos ? n : b.size() - pos;
      if (!boundary(b, pos) || !boundary(b, pos + len)) break;
      FUZZ_CHECK(same(a.substr(pos, n), b.substr(pos, n)));
      FUZZ_CHECK(same(a.str().substr(pos), b.substr(pos)) == boundary(b, pos));
      break;
    }
    case 5: {
      std2::string p = piece(mut in);
      std::string needle(p.data(), p.size());
      std::size_t pos = mut in.below(b.size() + 3);
      FUZZ_CHECK(a.find(p.str(), pos) == b.find(needle, pos));
      FUZZ_CHECK(a.find(p.str()) == b.find(needle));
      FUZZ_CHECK(a.rfind(p.str()) == b.rfind(needle));
      FUZZ_CHECK(a.contains(p.str()) == (b.find(needle) != std::string::npos));
      FUZZ_CHECK(a.starts_with(p.str()) == b.starts_with(needle));
      FUZZ_CHECK(a.ends_with(p.str()) == b.ends_with(needle));
      break;
    }
    case 6: {
      char c = "ab, \n"[mut in.byte() % 5];
      std::size_t pos = mut in.below(b.size() + 3);
      FUZZ_CHECK(a.find(c, pos) == b.find(c, pos));
      break;
    }
    case 7: {
      std::size_t first = 0;
      while (first < b.size() && space(b[first])) ++first;
      std::size_t last = b.size();
      while (last > first && space(b[last - 1])) --last;
      FUZZ_CHECK(same(a.trim(), b.substr(first, last - first)));
      FUZZ_CHECK(same(a.trim_start(), b.substr(first)));
      std::size_t end = b.size();
      while (end > 0 && space(b[end - 1])) --end;
      FUZZ_CHECK(same(a.trim_end(), b.substr(0, end)));
      break;
    }
    case 8: {
      // The pieces of a split, joined with the separator, are the text.
      const char* sep = (mut in.byte() & 1) ? "," : ", ";
      std::size_t sep_len = std::strlen(sep);
      std2::string_view sv = (sep_len == 1) ? std2::string_view(",") : std2::string_view(", ");
      auto pieces = a.str().split(sv);
      std::size_t at = 0;
      for (;;) {
        auto got = mut pieces.next();
        std::size_t next = at <= b.size() ? b.find(sep, at) : std::string::npos;
        if (at > b.size()) {
          FUZZ_CHECK(got.is_none());
          break;
        }
        FUZZ_CHECK(got.is_some());
        std::size_t stop = next == std::string::npos ? b.size() : next;
        FUZZ_CHECK(same((rel got).or_panic(), b.substr(at, stop - at)));
        at = next == std::string::npos ? b.size() + 1 : next + sep_len;
      }
      break;
    }
    case 9: {
      if ((mut in.byte() & 3) == 0) {
        mut a.clear();
        fz::clear(mut b);
      }
      break;
    }
    case 10: {
      std::size_t n = mut in.below(300);
      mut a.reserve(n);
      FUZZ_CHECK(a.capacity() >= n);
      break;
    }
    case 11: {
      std2::string p = piece(mut in);
      std::string other(p.data(), p.size());
      FUZZ_CHECK((a == p) == (b == other));
      FUZZ_CHECK((a != p) == (b != other));
      FUZZ_CHECK((a < p) == (b < other));
      FUZZ_CHECK((a.compare(p) < 0) == (b.compare(other) < 0));
      FUZZ_CHECK((a.str() == p.str()) == (b == other));
      break;
    }
    case 12: {
      std2::string p = piece(mut in);
      std2::string sum = a + p.str();
      FUZZ_CHECK(same(sum, b + std::string(p.data(), p.size())));
      std2::string copy = cpy a;
      FUZZ_CHECK(copy == a);
      break;
    }
    case 13: {
      // Every prefix that ends on a boundary is a valid view; the others
      // are refused.
      std::size_t n = mut in.below(b.size() + 1);
      auto checked = std2::checked_string_view(std2::subslice(a.slice(), 0, n));
      FUZZ_CHECK(checked.is_some() == boundary(b, n));
      break;
    }
    case 14: {
      FUZZ_CHECK(std2::hash<std2::string>()(a) == std2::hash<std2::string_view>()(a.str()));
      std2::string copy = cpy a;
      FUZZ_CHECK(std2::hash<std2::string>()(a) == std2::hash<std2::string>()(copy));
      break;
    }
    case 15: {
      std::size_t pos = mut in.below(b.size() + 1);
      std::size_t n = mut in.below(8);
      std::size_t len = n < b.size() - pos ? n : b.size() - pos;
      if (!boundary(b, pos) || !boundary(b, pos + len)) break;
      std2::string p = piece(mut in);
      mut a.replace(pos, n, p.str());
      fz::replace_text(mut b, pos, n, p.data(), p.size());
      break;
    }
    case 16: {
      // pop_back removes one whole character: back to the last boundary.
      auto c = mut a.pop_back();
      FUZZ_CHECK(c.is_some() == !b.empty());
      if (b.empty()) break;
      std::size_t start = b.size() - 1;
      while (start > 0 && !boundary(b, start)) --start;
      char32_t want = static_cast<unsigned char>(b[start]);
      if (b.size() - start == 2)
        want = ((want & 0x1f) << 6) | (static_cast<unsigned char>(b[start + 1]) & 0x3f);
      FUZZ_CHECK((rel c).or_panic() == want);
      fz::erase_range(mut b, start, b.size() - start);
      break;
    }
    case 17: {
      std::string upper = cpy b;
      std::string lower = cpy b;
      fz::ascii_upper(mut upper);
      fz::ascii_lower(mut lower);
      FUZZ_CHECK(same(a.to_upper(), upper));
      FUZZ_CHECK(same(a.to_lower(), lower));
      FUZZ_CHECK(same(a.to_upper().to_lower(), lower));
      break;
    }
    case 18: {
      // Lines: split at line feeds, drop one carriage return before each,
      // and no empty line after a final line feed.
      auto lines = a.str().lines();
      std::size_t at = 0;
      while (at < b.size()) {
        std::size_t nl = b.find('\n', at);
        std::size_t end = nl == std::string::npos ? b.size() : nl;
        std::size_t line_end = end;
        if (nl != std::string::npos && end > at && b[end - 1] == '\r') --line_end;
        auto got = mut lines.next();
        FUZZ_CHECK(got.is_some());
        FUZZ_CHECK(same((rel got).or_panic(), b.substr(at, line_end - at)));
        at = nl == std::string::npos ? b.size() : nl + 1;
      }
      FUZZ_CHECK(mut lines.next().is_none());
      break;
    }
    case 19: {
      // One character per boundary, each ending at the next boundary.
      auto chars = a.str().chars();
      std::size_t count = 0;
      for (;;) {
        std::size_t before = chars.position();
        auto c = mut chars.next();
        if (c.is_none()) break;
        FUZZ_CHECK(boundary(b, before));
        FUZZ_CHECK(boundary(b, chars.position()));
        if (chars.position() - before == 1)
          FUZZ_CHECK((rel c).or_panic() == static_cast<char32_t>(static_cast<unsigned char>(b[before])));
        ++count;
      }
      std::size_t want = 0;
      for (std::size_t i = 0; i < b.size(); ++i)
        if (boundary(b, i)) ++want;
      FUZZ_CHECK(count == want);
      FUZZ_CHECK(chars.position() == b.size());
      break;
    }
    case 20: {
      const char* set = (mut in.byte() & 1) ? ", " : "ab\n";
      std2::string_view sv = (set[0] == ',') ? std2::string_view(", ") : std2::string_view("ab\n");
      std::size_t pos = mut in.below(b.size() + 3);
      FUZZ_CHECK(a.find_first_of(sv, pos) == b.find_first_of(set, pos));
      FUZZ_CHECK(a.find_first_of(sv) == b.find_first_of(set));
      FUZZ_CHECK(a.find_last_of(sv) == b.find_last_of(set));
      break;
    }
    default: {
      // Parsing and printing numbers round-trip.
      int x = mut in.value() * 1000 + static_cast<int>(mut in.byte());
      std2::string t = std2::to_string(x);
      FUZZ_CHECK(same(t, std::to_string(x)));
      FUZZ_CHECK(std2::parse<int>(t.str()).or_panic() == x);
      break;
    }
    }
    FUZZ_CHECK(same(a, b));
    FUZZ_CHECK(a.empty() == b.empty());
    FUZZ_CHECK(a.capacity() >= a.size());
  }
  return 0;
}
