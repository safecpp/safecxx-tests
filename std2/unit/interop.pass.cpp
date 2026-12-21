// Conversions between std2 and std (std2/interop.h). Text into std2 is
// checked (from_std gives none for ill-formed UTF) or repaired
// (from_std_lossy replaces each maximal ill-formed subpart with U+FFFD, as
// Rust's String::from_utf8_lossy does); text out of std2 is copied as is.
// Vectors move their elements across; a std::vector is left empty. A slice
// becomes a std::span and back. The legacy objects live in unsafe blocks,
// since their destructors are not safe.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"
#include <std2/interop.h>

#feature on safety

bool lossy_is(std2::string_view input_bytes, std2::string_view expected) safe {
  unsafe { std::string in(input_bytes.data(), input_bytes.size()); }
  std2::string out = std2::from_std_lossy(^const in);
  return out.str() == expected;
}

// Builds a std::string from raw bytes, which may be ill-formed.
std::string bytes(const [char; dyn]^ units) safe {
  unsafe { return std::string((*units)~as_pointer, (*units)~length); }
}

int main() safe {
  // Well-formed text converts both ways.
  unsafe { std::string good("h\xc3\xa9llo"); }
  std2::optional<std2::string> g = std2::from_std(^const good);
  CHECK(g.is_some());
  std2::string gs = (rel g).or_panic();
  CHECK(gs.size() == 6);
  unsafe { std::string back = std2::to_std(^const gs); }
  unsafe { CHECK(back == good); }
  unsafe { std::string from_view = std2::to_std(gs.str()); }
  unsafe { CHECK(from_view == good); }
  unsafe { std::string_view raw_view = std2::to_std_view(gs.str()); }
  unsafe { CHECK(raw_view.size() == 6); }

  // Ill-formed text is refused by from_std.
  [char; 3] bad_units { 'a', char(0xff), 'b' };
  unsafe { std::string bad = bytes(^const bad_units); }
  CHECK(std2::from_std(^const bad).is_none());
  unsafe { CHECK(std2::from_std(std::string_view(bad)).is_none()); }
  unsafe { CHECK(std2::from_std(std::string_view(good)).is_some()); }

  // And repaired by from_std_lossy.
  CHECK(std2::from_std_lossy(^const bad).str() ==
        std2::string_view("a\xef\xbf\xbd" "b"));
  [char; 2] truncated { char(0xe2), char(0x82) };
  unsafe { std::string t = bytes(^const truncated); }
  CHECK(std2::from_std_lossy(^const t).str() == std2::string_view("\xef\xbf\xbd"));
  [char; 3] surrogate { char(0xed), char(0xa0), char(0x80) };
  unsafe { std::string su = bytes(^const surrogate); }
  CHECK(std2::from_std_lossy(^const su).str() ==
        std2::string_view("\xef\xbf\xbd\xef\xbf\xbd\xef\xbf\xbd"));
  [char; 2] overlong { char(0xc0), char(0x80) };
  unsafe { std::string ov = bytes(^const overlong); }
  CHECK(std2::from_std_lossy(^const ov).str() ==
        std2::string_view("\xef\xbf\xbd\xef\xbf\xbd"));
  [char; 4] cut_emoji { 'x', char(0xf0), char(0x9f), char(0x98) };
  unsafe { std::string ce = bytes(^const cut_emoji); }
  CHECK(std2::from_std_lossy(^const ce).str() == std2::string_view("x\xef\xbf\xbd"));
  CHECK(std2::from_std_lossy(^const good).str() == gs.str());

  // Vectors move their elements; the std::vector is left empty.
  unsafe { std::vector<int> sv { 1, 2, 3 }; }
  std2::vector<int> v = std2::from_std(^sv);
  CHECK(v.size() == 3 && v[2] == 3);
  unsafe { CHECK(sv.empty()); }
  unsafe { std::vector<int> w = std2::to_std(rel v); }
  unsafe { CHECK(w.size() == 3 && w[0] == 1); }

  // A slice becomes a span and back.
  std2::vector<int> v2 { 4, 5, 6 };
  unsafe { std::span<const int> sp = std2::to_std(v2.slice()); }
  unsafe { CHECK(sp.size() == 3 && sp[1] == 5); }
  unsafe { const [int; dyn]^ again = std2::from_std(sp); }
  CHECK((*again)~length == 3 && again[2] == 6);
  unsafe { std::span<int> msp = std2::to_std(mut v2.slice()); }
  unsafe { msp[0] = 40; }
  CHECK(v2[0] == 40);
  return 0;
}
