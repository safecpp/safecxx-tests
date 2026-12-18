// The json11 port (apps/json11): its safe core (core.cpp) parses and
// serializes through std2 types, and the legacy json11 API (json11.cpp)
// wraps it. This file drives the core directly in safe code; the second
// program is json11's own test, which uses the legacy API.
// REQUIRES: safecxx, app-json11
// RUN: %safecxx -std=c++20 -O -I %S/../../apps/json11 %s %S/../../apps/json11/core.cpp -lstdc++ -lm -fno-exceptions -o %t
// RUN: %t | FileCheck %s
// RUN: %safecxx -std=c++20 -O -Wno-unqualified-std-cast-call %S/../../apps/json11/json11.cpp %S/../../apps/json11/core.cpp %S/../../apps/json11/test.cpp -lstdc++ -lm -fno-rtti -fno-exceptions -o %t.legacy
// RUN: %t.legacy | FileCheck --check-prefix=LEGACY %s
// RUN: %safecxx -std=c++20 -Xclang -fsafecxx-port-report=%t.json -fsyntax-only %S/../../apps/json11/core.cpp
// RUN: FileCheck --check-prefix=REPORT %s < %t.json

#feature on safety
#include "core.hpp"

using namespace json11;

void show(std2::string_view label, const core::bytes^ text) safe {
  unsafe {
    printf("%.*s: %.*s\n", (int)label.size(), label.data(), (int)text.size(),
           reinterpret_cast<const char *>(text.data()));
  }
}

core::bytes bytes_of(std2::string_view text) safe {
  core::bytes out{};
  for (std::size_t i = 0; i < text.size(); ++i)
    mut out.push_back(static_cast<core::byte>(text.slice()[i]));
  return out;
}

void round_trip(std2::string_view label, std2::string_view text,
                bool comments) safe {
  core::bytes in = bytes_of(text);
  core::bytes out{};
  match(core::parse(in.slice(), comments)) {
    .ok(^value) => void(core::dump(*value, ^out));
    .err(^error) => void(out = cpy *error);
  };
  show(label, out);
}

int main() safe {
  round_trip("doc",
             "{\"b\": [1, 2.5, \"\\u00e9\\ud83d\\ude00\"], "
             "\"a\": null, \"c\": {\"t\": true}}",
             false);
  // Object keys come out sorted; non-ASCII stays raw UTF-8.
  // CHECK: doc: {"a": null, "b": [1, 2.5, "é😀"], "c": {"t": true}}

  round_trip("big", "[2147483648, 1e400, -0.0]", false);
  // json11 reads 10+ digit integers as doubles and dumps non-finite numbers
  // as null.
  // CHECK: big: [2147483648, null, -0]

  round_trip("comments", "/* c */ [1, // two\n 2]", true);
  // CHECK: comments: [1, 2]
  round_trip("no comments", "/* c */ [1, // two\n 2]", false);
  // CHECK: no comments: expected value, got '/' (47)

  round_trip("bad", "[1, 2", false);
  // CHECK: bad: unexpected end of input{{$}}

  core::bytes many = bytes_of("1 [2] {\"x\": 3} oops");
  core::MultiParse multi = core::parse_multi(many.slice(), false);
  unsafe {
    printf("multi %zu %zu %d\n", multi.values.size(), multi.stop_pos,
           multi.failed);
  }
  // As in json11, the value that failed is kept (as null) after the three
  // that parsed; stop_pos is just past the whitespace after the last good one.
  // CHECK: multi 4 15 1
}

// LEGACY: k1: v1
// LEGACY: obj: {"k1": "v1", "k2": 42, "k3": ["a", 123, true, false, null]}
// LEGACY: points_json: {{\[\[1, 2\], \[10, 20\], \[100, 200\]\]}}

// Every function the core defines is safe and portable to Rust.
// REPORT: "name": "json11::core::parse",
// REPORT: "rust": "&'l0 [u8]"
// REPORT: "rust": "Result<json11::core::Json, Vec<u8>>"
// REPORT-NOT: "safe": false
// REPORT-NOT: "portable": false
