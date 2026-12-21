// A JSON library written in Safe C++ with no unsafe code (Inputs/json.h):
// parsing every kind of value, escapes and surrogate pairs, the errors and
// where they are reported, the depth limit, writing and reading back,
// queries that return borrows into a document, and building and changing a
// document in place. Run under the address and undefined-behaviour
// sanitizers.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../std2/unit/Inputs/check.h"
#include "Inputs/json.h"

#feature on safety

json::value parsed(std2::str text) safe {
  return json::parse(text).expect("the text is JSON");
}

// The offset a text is rejected at.
std::size_t rejected_at(std2::str text) safe {
  json::result r = json::parse(text);
  CHECK(r.is_err());
  return (rel r).err_or_panic().offset;
}

std2::string message_of(std2::str text) safe {
  json::result r = json::parse(text);
  CHECK(r.is_err());
  return (rel r).err_or_panic().message;
}

void scalars() safe {
  CHECK(match (parsed("null")) -> bool { .null => true; _ => false; });
  CHECK(match (parsed(" true ")) -> bool { .boolean(b) => b; _ => false; });
  CHECK(match (parsed("false")) -> bool { .boolean(b) => !b; _ => false; });

  json::value n = parsed("-12.5e2");
  CHECK(json::as_number(^const n).or_panic() == -1250.0);
  CHECK(json::as_number(^const parsed("0")).or_panic() == 0.0);
  CHECK(json::as_number(^const parsed("1E-2")).or_panic() == 0.01);
  CHECK(json::as_string(^const n).is_none());

  json::value s = parsed("\"plain\"");
  CHECK(json::as_string(^const s).or_panic() == std2::str("plain"));
}

void strings() safe {
  json::value escapes = parsed("\"a\\\"b\\\\c\\/d\\b\\f\\n\\r\\t\"");
  CHECK(json::as_string(^const escapes).or_panic() ==
        std2::str("a\"b\\c/d\b\f\n\r\t"));

  // \u00e9 is two bytes of UTF-8, \u20ac three, and the pair four.
  json::value unicode = parsed("\"\\u00e9\\u20ac\\ud83d\\ude00\"");
  std2::str text = json::as_string(^const unicode).or_panic();
  CHECK_EQ(text.size(), 9u);
  CHECK(text == std2::str("\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80"));

  // Characters outside ASCII are copied through.
  json::value raw = parsed("\"caf\xc3\xa9 \\u0041\"");
  CHECK(json::as_string(^const raw).or_panic() == std2::str("caf\xc3\xa9 A"));

  CHECK(json::as_string(^const parsed("\"\"")).or_panic().empty());
}

void containers() safe {
  json::value doc = parsed(
      "{ \"name\": \"probe\", \"tags\": [\"a\", \"b\", [1, 2, {\"deep\": null}]],"
      " \"size\": 3, \"ok\": true, \"empty\": {}, \"none\": [] }");

  CHECK(json::as_string(json::member(^const doc, "name").or_panic()).or_panic() ==
        std2::str("probe"));
  CHECK(json::as_number(json::member(^const doc, "size").or_panic()).or_panic() == 3.0);
  CHECK(json::member(^const doc, "missing").is_none());
  CHECK(json::member(json::member(^const doc, "name").or_panic(), "x").is_none());

  // Borrows into the document, one inside the other.
  const json::value^ tags = json::member(^const doc, "tags").or_panic();
  const json::value^ inner = json::element(tags, 2).or_panic();
  const json::value^ deep = json::element(inner, 2).or_panic();
  CHECK(match (*json::member(deep, "deep").or_panic()) -> bool {
    .null => true;
    _ => false;
  });
  CHECK(json::element(tags, 3).is_none());
  CHECK(json::element(deep, 0).is_none());
  CHECK_EQ(json::count(tags), 8u);
  CHECK_EQ(json::count(^const doc), 14u);

  // Of two members with one name, the later is kept.
  json::value twice = parsed("{\"k\": 1, \"k\": 2}");
  CHECK(json::as_number(json::member(^const twice, "k").or_panic()).or_panic() == 2.0);
  CHECK_EQ(json::count(^const twice), 2u);
}

void errors() safe {
  CHECK_EQ(rejected_at(""), 0u);
  CHECK_EQ(rejected_at("   "), 3u);
  CHECK_EQ(rejected_at("nul"), 0u);
  CHECK_EQ(rejected_at("true false"), 5u);
  CHECK_EQ(rejected_at("[1, 2"), 5u);
  CHECK_EQ(rejected_at("[1,]"), 3u);
  CHECK_EQ(rejected_at("[1 2]"), 3u);
  CHECK_EQ(rejected_at("{\"a\" 1}"), 5u);
  CHECK_EQ(rejected_at("{\"a\": 1,}"), 8u);
  CHECK_EQ(rejected_at("{a: 1}"), 1u);
  CHECK_EQ(rejected_at("01"), 1u);
  CHECK_EQ(rejected_at("-"), 1u);
  CHECK_EQ(rejected_at("1."), 2u);
  CHECK_EQ(rejected_at("1e+"), 3u);
  CHECK_EQ(rejected_at("+1"), 0u);
  CHECK_EQ(rejected_at("\"open"), 5u);
  CHECK_EQ(rejected_at("\"bad \\q\""), 6u);
  CHECK_EQ(rejected_at("\"\\u12g4\""), 5u);
  CHECK_EQ(rejected_at("\"\\ud83d\""), 7u);
  CHECK_EQ(rejected_at("\"\\ud83d\\u0041\""), 13u);
  CHECK_EQ(rejected_at("\"\\ude00\""), 7u);
  CHECK_EQ(rejected_at("\"line\nbreak\""), 5u);
  CHECK_EQ(rejected_at("\"\\"), 2u);

  CHECK(message_of("[1,]") == std2::string("expected a value"));
  CHECK(message_of("{\"a\" 1}") == std2::string("expected ':'"));
  CHECK(message_of("\"open") == std2::string("unterminated string"));
}

// A text of n arrays, one inside the other.
std2::string nested(int n) safe {
  std2::string text{};
  for (int i = 0; i < n; ++i) mut text.push_back('[');
  for (int i = 0; i < n; ++i) mut text.push_back(']');
  return rel text;
}

void depth() safe {
  std2::string deepest = nested(json::max_depth);
  json::value v = parsed(deepest.str());
  CHECK_EQ(json::count(^const v), static_cast<std::size_t>(json::max_depth));

  std2::string too_deep = nested(json::max_depth + 1);
  CHECK_EQ(rejected_at(too_deep.str()), static_cast<std::size_t>(json::max_depth));
  CHECK(message_of(too_deep.str()) == std2::string("nested too deeply"));

  // The limit is on nesting, not on how many arrays a text has.
  CHECK(json::parse("[[[]], [[]], [[]], [[]]]").is_ok());
}

void writing() safe {
  CHECK(json::dump(^const parsed(" [ 1 , 2.5 , -3e2 , true , null ] ")) ==
        std2::string("[1,2.5,-300,true,null]"));
  // Members come out in key order.
  CHECK(json::dump(^const parsed("{\"b\": [], \"a\": {}}")) ==
        std2::string("{\"a\":{},\"b\":[]}"));
  CHECK(json::dump(^const parsed("\"q\\\"\\\\\\n\\u0001\\u001f \\u00e9\"")) ==
        std2::string("\"q\\\"\\\\\\n\\u0001\\u001f \xc3\xa9\""));

  // A number that is not finite has no JSON text.
  json::value huge = parsed("1e999");
  CHECK(json::dump(^const huge) == std2::string("null"));

  // What is written reads back as the same value.
  std2::str text = "{\"list\": [1, [2, [3, {\"x\": \"y\\tz\"}]], false],"
                   " \"n\": -0.125, \"s\": \"\\ud83d\\ude00\"}";
  json::value first = parsed(text);
  std2::string written = json::dump(^const first);
  json::value second = parsed(written.str());
  CHECK(json::equal(^const first, ^const second));
  CHECK(json::dump(^const second) == written);

  CHECK(!json::equal(^const parsed("[1, 2]"), ^const parsed("[1, 3]")));
  CHECK(!json::equal(^const parsed("[1, 2]"), ^const parsed("[1, 2, 3]")));
  CHECK(!json::equal(^const parsed("{\"a\": 1}"), ^const parsed("{\"b\": 1}")));
  CHECK(!json::equal(^const parsed("1"), ^const parsed("\"1\"")));
  CHECK(json::equal(^const parsed("{\"a\": 1, \"b\": 2}"),
                    ^const parsed("{\"b\": 2, \"a\": 1}")));
}

void bump_array(json::array_type^ items) safe;
void bump_object(json::object_type^ members) safe;

// Adds one to every number in a value, in place.
void bump(json::value^ v) safe {
  match (*v) {
    .number(^n) => void(*n += 1.0);
    .array(^items) => bump_array(items);
    .object(^members) => bump_object(members);
    _ => void();
  };
}

void bump_array(json::array_type^ items) safe {
  for (std::size_t i = 0; i < items.size(); ++i)
    bump(^mut items[i]);
}

void bump_object(json::object_type^ members) safe {
  mut members.for_each([](const std2::string^ key, json::value^ member) safe {
    bump(member);
  });
}

void building() safe {
  json::array_type list{};
  for (int i = 0; i < 3; ++i)
    mut list.push_back(.number(static_cast<double>(i)));
  mut list.push_back(.string(std2::string("end")));

  json::object_type members{};
  mut members.insert(std2::string("list"), .array(rel list));
  mut members.insert(std2::string("flag"), .boolean(false));
  mut members.insert(std2::string("n"), .number(41.0));
  json::value doc = .object(rel members);
  CHECK(json::dump(^const doc) ==
        std2::string("{\"flag\":false,\"list\":[0,1,2,\"end\"],\"n\":41}"));

  bump(^mut doc);
  CHECK(json::dump(^const doc) ==
        std2::string("{\"flag\":false,\"list\":[1,2,3,\"end\"],\"n\":42}"));

  // A member is replaced, and what it held is returned.
  bool replaced = match (mut doc) -> bool {
    .object(^m) => match (mut m.insert(std2::string("flag"), .null)) -> bool {
      .some(.boolean(b)) => !b;
      _ => false;
    };
    _ => false;
  };
  CHECK(replaced);
  CHECK(json::dump(^const doc) ==
        std2::string("{\"flag\":null,\"list\":[1,2,3,\"end\"],\"n\":42}"));

  // A document moves into another one.
  json::array_type outer{};
  mut outer.push_back(rel doc);
  mut outer.push_back(parsed("[]"));
  json::value wrapped = .array(rel outer);
  CHECK_EQ(json::count(^const wrapped), 10u);
}

int main() safe {
  scalars();
  strings();
  containers();
  errors();
  depth();
  writing();
  building();
  return 0;
}
