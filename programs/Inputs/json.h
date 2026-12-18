// A JSON library written from scratch in Safe C++, with no unsafe code: a
// value type, a strict parser (RFC 8259) that reports the offset of an
// error, a writer, and a few queries. It is a test of the language on a
// medium-sized program more than a library to use.
#ifndef SAFECXX_TEST_PROGRAMS_JSON_H
#define SAFECXX_TEST_PROGRAMS_JSON_H

#feature on safety
#include <std2.h>

namespace json {

// A JSON value. An object keeps its members in key order.
choice value {
  null,
  boolean(bool),
  number(double),
  string(std2::string),
  array(std2::vector<value>),
  object(std2::map<std2::string, value>),
};

using array_type = std2::vector<value>;
using object_type = std2::map<std2::string, value>;

// Why a text is not JSON, and the offset in bytes of the character that
// showed it.
struct error {
  std2::string message;
  std::size_t offset;
};

using result = std2::expected<value, error>;

// Arrays and objects nested deeper than this are an error, so that the
// parser's recursion is bounded whatever the input.
inline constexpr int max_depth = 128;

namespace detail {

inline bool is_digit(char c) noexcept safe { return c >= '0' && c <= '9'; }

inline bool is_space(char c) noexcept safe {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

// The value of a hexadecimal digit, or -1.
inline int hex_value(char c) noexcept safe {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

inline char hex_digit(unsigned v) noexcept safe {
  return static_cast<char>(v < 10 ? '0' + v : 'a' + (v - 10));
}

// The parser: a position in the text. Each parse function leaves the
// position after what it read, or at the character it rejects.
struct parser/(a) {
  std2::str/a text;
  std::size_t pos;
  int depth;

  bool at_end(const self^) noexcept safe {
    return self->pos >= self->text.size();
  }

  // The character at the position, or 0 at the end. A text can hold a 0
  // itself; it is no part of any token outside a string, and inside one it
  // is rejected as a control character before this matters.
  char peek(const self^) noexcept safe {
    if (self.at_end()) return 0;
    return self->text.slice()[self->pos];
  }

  error fail(const self^, std2::str message) safe {
    return error{std2::string(message), self->pos};
  }

  void skip_space(self^) noexcept safe {
    while (!self.at_end() && is_space(self.peek()))
      ++self->pos;
  }

  // Reads the rest of a literal whose first character is at the position.
  bool literal(self^, std2::str word) noexcept safe {
    if (!self->text.substr(self->pos).starts_with(word))
      return false;
    self->pos += word.size();
    return true;
  }

  result parse_number(self^) safe {
    std::size_t start = self->pos;
    if (self.peek() == '-') ++self->pos;
    if (self.peek() == '0') {
      ++self->pos;
    } else if (is_digit(self.peek())) {
      while (is_digit(self.peek())) ++self->pos;
    } else {
      return .err(self.fail("expected a digit"));
    }
    if (self.peek() == '.') {
      ++self->pos;
      if (!is_digit(self.peek()))
        return .err(self.fail("expected a digit after '.'"));
      while (is_digit(self.peek())) ++self->pos;
    }
    if (self.peek() == 'e' || self.peek() == 'E') {
      ++self->pos;
      if (self.peek() == '+' || self.peek() == '-') ++self->pos;
      if (!is_digit(self.peek()))
        return .err(self.fail("expected a digit in the exponent"));
      while (is_digit(self.peek())) ++self->pos;
    }
    std2::str digits = self->text.substr(start, self->pos - start);
    return match (std2::parse<double>(digits)) -> result {
      .ok(d) => .ok(.number(d));
      .err(_) => .err(error{std2::string("invalid number"), start});
    };
  }

  // Reads four hexadecimal digits.
  std2::expected<unsigned, error> parse_hex4(self^) safe {
    unsigned code = 0;
    for (int i = 0; i < 4; ++i) {
      int digit = hex_value(self.peek());
      if (digit < 0)
        return .err(self.fail("expected four hexadecimal digits"));
      code = code * 16 + static_cast<unsigned>(digit);
      ++self->pos;
    }
    return .ok(code);
  }

  // Reads the escape after a backslash and appends what it stands for.
  std2::optional<error> parse_escape(self^, std2::string^ out) safe {
    char c = self.peek();
    ++self->pos;
    switch (c) {
    case '"': mut out.push_back('"'); return .none;
    case '\\': mut out.push_back('\\'); return .none;
    case '/': mut out.push_back('/'); return .none;
    case 'b': mut out.push_back('\b'); return .none;
    case 'f': mut out.push_back('\f'); return .none;
    case 'n': mut out.push_back('\n'); return .none;
    case 'r': mut out.push_back('\r'); return .none;
    case 't': mut out.push_back('\t'); return .none;
    case 'u': break;
    default:
      --self->pos;
      return .some(self.fail("invalid escape"));
    }

    unsigned code = match (mut self.parse_hex4()) -> unsigned {
      .ok(v) => v;
      .err(e) => return .some(rel e);
    };
    if (code >= 0xdc00 && code <= 0xdfff)
      return .some(self.fail("low surrogate without a high one"));
    if (code >= 0xd800 && code <= 0xdbff) {
      // A high surrogate is the first half of a pair.
      if (!mut self.literal("\\u"))
        return .some(self.fail("expected a low surrogate"));
      unsigned low = match (mut self.parse_hex4()) -> unsigned {
        .ok(v) => v;
        .err(e) => return .some(rel e);
      };
      if (low < 0xdc00 || low > 0xdfff)
        return .some(self.fail("expected a low surrogate"));
      code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
    }
    mut out.push(static_cast<char32_t>(code));
    return .none;
  }

  // Reads a string whose opening quote is at the position.
  std2::expected<std2::string, error> parse_string(self^) safe {
    ++self->pos;
    std2::string out{};
    // The characters between escapes are appended a run at a time. A run
    // ends at a quote or a backslash, so it is whole characters of the text.
    std::size_t run = self->pos;
    while (true) {
      if (self.at_end())
        return .err(self.fail("unterminated string"));
      char c = self.peek();
      if (c == '"' || c == '\\') {
        mut out.append(self->text.substr(run, self->pos - run));
        ++self->pos;
        if (c == '"') return .ok(rel out);
        if (self.at_end())
          return .err(self.fail("unterminated string"));
        match (mut self.parse_escape(^mut out)) {
          .some(e) => return .err(rel e);
          .none => void();
        };
        run = self->pos;
      } else if (static_cast<unsigned char>(c) < 0x20) {
        return .err(self.fail("control character in a string"));
      } else {
        ++self->pos;
      }
    }
  }

  // Reads an array whose '[' is at the position.
  result parse_array(self^) safe {
    ++self->pos;
    array_type items{};
    mut self.skip_space();
    if (self.peek() == ']') {
      ++self->pos;
      return .ok(.array(rel items));
    }
    while (true) {
      value item = match (mut self.parse_value()) -> value {
        .ok(v) => rel v;
        .err(e) => return .err(rel e);
      };
      mut items.push_back(rel item);
      mut self.skip_space();
      char c = self.peek();
      if (c == ',') {
        ++self->pos;
      } else if (c == ']') {
        ++self->pos;
        return .ok(.array(rel items));
      } else {
        return .err(self.fail("expected ',' or ']'"));
      }
    }
  }

  // Reads an object whose '{' is at the position. Of two members with one
  // key, the later one is kept.
  result parse_object(self^) safe {
    ++self->pos;
    object_type members{};
    mut self.skip_space();
    if (self.peek() == '}') {
      ++self->pos;
      return .ok(.object(rel members));
    }
    while (true) {
      mut self.skip_space();
      if (self.peek() != '"')
        return .err(self.fail("expected a string for a member's name"));
      std2::string key = match (mut self.parse_string()) -> std2::string {
        .ok(s) => rel s;
        .err(e) => return .err(rel e);
      };
      mut self.skip_space();
      if (self.peek() != ':')
        return .err(self.fail("expected ':'"));
      ++self->pos;
      value member = match (mut self.parse_value()) -> value {
        .ok(v) => rel v;
        .err(e) => return .err(rel e);
      };
      mut members.insert(rel key, rel member);
      mut self.skip_space();
      char c = self.peek();
      if (c == ',') {
        ++self->pos;
      } else if (c == '}') {
        ++self->pos;
        return .ok(.object(rel members));
      } else {
        return .err(self.fail("expected ',' or '}'"));
      }
    }
  }

  result parse_nested(self^) safe {
    if (self->depth >= max_depth)
      return .err(self.fail("nested too deeply"));
    ++self->depth;
    result r = self.peek() == '[' ? mut self.parse_array()
                                  : mut self.parse_object();
    --self->depth;
    return rel r;
  }

  // Reads a value, after any space before it.
  result parse_value(self^) safe {
    mut self.skip_space();
    if (self.at_end())
      return .err(self.fail("expected a value"));
    char c = self.peek();
    if (c == '[' || c == '{')
      return mut self.parse_nested();
    if (c == '"') {
      return match (mut self.parse_string()) -> result {
        .ok(s) => .ok(.string(rel s));
        .err(e) => .err(rel e);
      };
    }
    if (c == '-' || is_digit(c))
      return mut self.parse_number();
    if (mut self.literal("null")) return .ok(.null);
    if (mut self.literal("true")) return .ok(.boolean(true));
    if (mut self.literal("false")) return .ok(.boolean(false));
    return .err(self.fail("expected a value"));
  }
};

// Appends a string as JSON writes it.
inline void write_string(std2::str s, std2::string^ out) safe {
  mut out.push_back('"');
  // What needs no escape is appended a run at a time; a run ends at an
  // ASCII character, so it is whole characters.
  std::size_t run = 0;
  for (std::size_t i = 0; i < s.size(); ++i) {
    char c = s.slice()[i];
    unsigned char u = static_cast<unsigned char>(c);
    if (c != '"' && c != '\\' && u >= 0x20)
      continue;
    mut out.append(s.substr(run, i - run));
    run = i + 1;
    switch (c) {
    case '"': mut out.append("\\\""); break;
    case '\\': mut out.append("\\\\"); break;
    case '\b': mut out.append("\\b"); break;
    case '\f': mut out.append("\\f"); break;
    case '\n': mut out.append("\\n"); break;
    case '\r': mut out.append("\\r"); break;
    case '\t': mut out.append("\\t"); break;
    default:
      mut out.append("\\u00");
      mut out.push_back(hex_digit(u >> 4));
      mut out.push_back(hex_digit(u & 15));
      break;
    }
  }
  mut out.append(s.substr(run));
  mut out.push_back('"');
}

void write_array(const array_type^ items, std2::string^ out) safe;
void write_object(const object_type^ members, std2::string^ out) safe;

inline void write_value(const value^ v, std2::string^ out) safe {
  match (*v) {
    .null => mut out.append("null");
    .boolean(b) => mut out.append(b ? std2::str("true") : std2::str("false"));
    // JSON has no text for a number that is not finite.
    .number(d) => d - d == 0.0 ? mut out.append(std2::to_string(d).str())
                               : mut out.append("null");
    .string(^const s) => write_string(s.str(), out);
    .array(^const items) => write_array(items, out);
    .object(^const members) => write_object(members, out);
  };
}

inline void write_array(const array_type^ items, std2::string^ out) safe {
  mut out.push_back('[');
  bool first = true;
  for (const value^ item : items.iter()) {
    if (!first) mut out.push_back(',');
    first = false;
    write_value(item, out);
  }
  mut out.push_back(']');
}

inline void write_object(const object_type^ members, std2::string^ out) safe {
  mut out.push_back('{');
  bool first = true;
  for (const std2::map_entry<std2::string, value>^ member : members.iter()) {
    if (!first) mut out.push_back(',');
    first = false;
    write_string(member->key.str(), out);
    mut out.push_back(':');
    write_value(^const member->value, out);
  }
  mut out.push_back('}');
}

} // namespace detail

// The value a text spells. The whole text must be one value, with nothing
// but space around it.
inline result parse(std2::str text) safe {
  detail::parser p{text, 0, 0};
  result r = mut p.parse_value();
  if (r.is_err()) return rel r;
  mut p.skip_space();
  if (!p.at_end())
    return .err(p.fail("unexpected text after the value"));
  return rel r;
}

// The text of a value, with no space in it.
inline std2::string dump(const value^ v) safe {
  std2::string out{};
  detail::write_value(v, ^mut out);
  return rel out;
}

// The member of an object with this name, if v is an object that has one.
inline auto member/(a)(const value^/a v, std2::str name) safe
    -> std2::optional<const value^/a> {
  return match (*v) -> std2::optional<const value^/a> {
    .object(^const members) => members.get(std2::string(name));
    _ => .none;
  };
}

// The element of an array at this index, if v is an array that long.
inline std2::optional<const value^> element(const value^ v, std::size_t index) safe {
  return match (*v) -> std2::optional<const value^> {
    .array(^const items) => index < items.size()
        ? std2::optional<const value^>(.some(^const items[index]))
        : std2::optional<const value^>(.none);
    _ => .none;
  };
}

inline std2::optional<double> as_number(const value^ v) safe {
  return match (*v) -> std2::optional<double> {
    .number(d) => .some(d);
    _ => .none;
  };
}

inline std2::optional<std2::str> as_string(const value^ v) safe {
  return match (*v) -> std2::optional<std2::str> {
    .string(^const s) => .some(s.str());
    _ => .none;
  };
}

bool equal_arrays(const array_type^ a, const array_type^ b) safe;
bool equal_objects(const object_type^ a, const object_type^ b) safe;

// Whether two values are the same: numbers by value, objects whatever the
// order their members were written in.
inline bool equal(const value^ a, const value^ b) safe {
  return match (*a) -> bool {
    .null => match (*b) -> bool { .null => true; _ => false; };
    .boolean(x) => match (*b) -> bool { .boolean(y) => x == y; _ => false; };
    .number(x) => match (*b) -> bool { .number(y) => x == y; _ => false; };
    .string(^const x) => match (*b) -> bool {
      .string(^const y) => *x == *y;
      _ => false;
    };
    .array(^const x) => match (*b) -> bool {
      .array(^const y) => equal_arrays(x, y);
      _ => false;
    };
    .object(^const x) => match (*b) -> bool {
      .object(^const y) => equal_objects(x, y);
      _ => false;
    };
  };
}

inline bool equal_arrays(const array_type^ a, const array_type^ b) safe {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!equal(^const a[i], ^const b[i])) return false;
  return true;
}

inline bool equal_objects(const object_type^ a, const object_type^ b) safe {
  if (a.size() != b.size()) return false;
  // Both are in key order.
  for (std::size_t i = 0; i < a.size(); ++i) {
    const std2::map_entry<std2::string, value>^ x = ^const a.entries()[i];
    const std2::map_entry<std2::string, value>^ y = ^const b.entries()[i];
    if (!(x->key == y->key) || !equal(^const x->value, ^const y->value))
      return false;
  }
  return true;
}

void count_array(const array_type^ items, std::size_t^ n) safe;
void count_object(const object_type^ members, std::size_t^ n) safe;

// How many values a value holds, itself included.
inline std::size_t count(const value^ v) safe {
  std::size_t n = 1;
  match (*v) {
    .array(^const items) => count_array(items, ^mut n);
    .object(^const members) => count_object(members, ^mut n);
    _ => void();
  };
  return n;
}

inline void count_array(const array_type^ items, std::size_t^ n) safe {
  for (const value^ item : items.iter())
    *n += count(item);
}

inline void count_object(const object_type^ members, std::size_t^ n) safe {
  for (const value^ item : members.values())
    *n += count(item);
}

} // namespace json

#endif // SAFECXX_TEST_PROGRAMS_JSON_H
