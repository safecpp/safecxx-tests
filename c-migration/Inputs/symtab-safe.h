// Stage 2 of the hard C migration fixture: Inputs/symtab.c as Safe C++. The
// numbers in brackets are the C idioms marked in that file; ../README.md has
// the table. Every function is safe. The one unsafe block is in real_bits.
#feature on safety
#include <std2.h>

// [6] errno and last_error: an error is a value that the failing function
// returns. Running out of memory is not one of them; it panics.
enum class error { invalid, bad_name, not_found };

// [3] The tagged union is a choice: a member can be read only through a
// match on the tag. [4] The reference count is rc, and the "owned" flag is
// gone, because a string always owns its text.
choice value {
  integer(long),
  real(double),
  text(std2::string),
  list(std2::vector<std2::rc<value>>);
};

// [8] The variadic constructor: the items come in a vector, whose length is
// the count.
inline std2::rc<value> make_list(std2::vector<std2::rc<value>> items) safe {
  value made = .list(rel items);
  return std2::rc<value>(rel made);
}

// [9] The table of function pointers indexed by the tag: one function per
// operation, each a match that must cover every alternative.
inline std2::string_view kind_name(const value^ v) safe {
  return match (*v) -> std2::string_view {
    .integer(_) => "int";
    .real(_) => "real";
    .text(_) => "text";
    .list(_) => "list";
  };
}

inline void print_value(const value^ v, std2::string^ out) safe;

inline void print_list(const std2::vector<std2::rc<value>>^ items, std2::string^ out) safe {
  mut out.append("[");
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (i != 0) mut out.append(",");
    print_value(*items[i], out);
  }
  mut out.append("]");
}

inline void print_text(const std2::string^ s, std2::string^ out) safe {
  mut out.append("'");
  mut out.append(s.str());
  mut out.append("'");
}

inline void print_number(std2::string digits, std2::string^ out) safe {
  mut out.append(digits.str());
}

inline void print_value(const value^ v, std2::string^ out) safe {
  match (*v) {
    .integer(i) => print_number(std2::to_string(i), out);
    .real(r) => print_number(std2::to_string(r), out);
    .text(s) => print_text(s, out);
    .list(items) => print_list(items, out);
  };
}

inline long weight(const value^ v) safe;

inline long weight_list(const std2::vector<std2::rc<value>>^ items) safe {
  long total = 0;
  for (std::size_t i = 0; i < items.size(); ++i)
    total += weight(*items[i]);
  return total;
}

inline long weight(const value^ v) safe {
  return match (*v) -> long {
    .integer(_) => 1L;
    .real(_) => 1L;
    .text(s) => static_cast<long>(s.size());
    .list(items) => weight_list(items);
  };
}

// [10] Type punning through a union. The bytes of a double are copied into
// an integer of the same size; nothing in the safe language does that, so
// this stays an unsafe block.
inline std::uint64_t real_bits(double d) safe {
  std::uint64_t bits = 0;
  unsafe { std::memcpy(&bits, &d, sizeof(bits)); }
  return bits;
}

// [5] The flexible array member is a string. The pointer to another symbol
// is that symbol's id: an id can outlive its symbol without dangling, and
// looking it up says whether the symbol is still there.
struct symbol {
  std2::string name;
  std2::optional<std::size_t> parent;
  std2::rc<value> val;

  symbol(std2::string n, std2::optional<std::size_t> p, std2::rc<value> v) safe
    : name(rel n), parent(rel p), val(rel v)
  {
  }
};

// [7] The stored callback. Its void* context is a typed shared borrow, and
// the table carries the lifetime of that borrow. What the callback changes
// through it is a cell, so the owner can still read it while the table
// exists.
using define_hook = void (*)(const symbol^, const std2::cell<int>^) safe;

// [6] The globals are one object, passed to the functions that use it.
// [1] The intrusive list is an ordered map from id to symbol: ids are handed
// out in order, so iteration is in order of definition, and removing a
// symbol leaves every other id valid.
struct table/(a) {
  std2::map<std::size_t, symbol> symbols;
  std::size_t next_id;
  define_hook hook;
  const std2::cell<int>^/a hook_ctx;

  table(define_hook h, const std2::cell<int>^/a ctx) safe
    : symbols(), next_id(0), hook(h), hook_ctx(ctx)
  {
  }
};

inline std2::optional<std::size_t> find(const table^ t, std2::string_view name) safe {
  const [std2::map_entry<std::size_t, symbol>; dyn]^ entries = t->symbols.entries();
  for (std::size_t i = 0; i < (*entries)~length; ++i)
    if (entries[i].value.name.str() == name) return .some(entries[i].key);
  return .none;
}

// [11] The goto cleanup is gone: val and the half-built symbol are dropped
// on whichever path leaves the function.
inline std2::expected<std::size_t, error> define(table^ t, std2::string_view name,
                                                 std2::rc<value> val) safe {
  if (name.empty()) return .err(error::invalid);
  const [char; dyn]^ units = name.slice();
  for (std::size_t i = 0; i < (*units)~length; ++i) {
    char c = units[i];
    bool ok = c == '_' || (c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z');
    if (!ok) return .err(error::bad_name);
  }
  std2::optional<std::size_t> parent = match (t->symbols.last()) -> std2::optional<std::size_t> {
    .some(e) => .some(e->key);
    .none => .none;
  };
  std::size_t id = t->next_id;
  ++t->next_id;
  mut t->symbols.insert(id, symbol(std2::string(name), rel parent, rel val));
  match (t->symbols.get(id)) {
    .some(s) => t->hook(s, t->hook_ctx);
    .none => void();
  };
  return .ok(id);
}

// Removes the symbol with this id; false if there is none. Symbols that
// named it as their parent now name its parent.
inline bool undefine(table^ t, std::size_t id) safe {
  std2::optional<symbol> removed = mut t->symbols.remove(id);
  if (removed.is_none()) return false;
  symbol gone = (rel removed).or_panic();
  std2::optional<std::size_t> grand = gone.parent;
  mut t->symbols.for_each([id, grand](const std::size_t^ key, symbol^ s) safe {
    bool child = match (s->parent) -> bool { .some(p) => p == id; .none => false; };
    if (child) s->parent = grand;
  });
  return true;
}

inline std2::expected<std2::string, error> text_of(const value^ v) safe {
  return match (*v) -> std2::expected<std2::string, error> {
    .text(s) => .ok(std2::string(s.str()));
    .integer(_) => .err(error::not_found);
    .real(_) => .err(error::not_found);
    .list(_) => .err(error::not_found);
  };
}

// [12] The out-parameter that handed over a malloc'd copy: the copy is the
// return value, and it frees itself.
inline std2::expected<std2::string, error> lookup_text(const table^ t, std2::string_view name) safe {
  std2::optional<std::size_t> id = find(t, name);
  if (id.is_none()) return .err(error::not_found);
  std::size_t key = (rel id).or_panic();
  return match (t->symbols.get(key)) -> std2::expected<std2::string, error> {
    .some(s) => text_of(*s->val);
    .none => .err(error::not_found);
  };
}

// [13] The cursor and end pointers are a view and a position in it. Every
// read is checked against the view's length.
inline char unit_at(std2::string_view text, std::size_t pos) safe {
  return text.slice()[pos];
}

inline std::size_t skip_space(std2::string_view text, std::size_t pos) safe {
  while (pos < text.size() && (unit_at(text, pos) == ' ' || unit_at(text, pos) == '\t'))
    ++pos;
  return pos;
}

inline std2::optional<std2::rc<value>> parse_value(std2::string_view text, std::size_t^ cursor) safe {
  std::size_t end = text.size();
  std::size_t p = skip_space(text, *cursor);

  if (p < end && unit_at(text, p) == '\'') {
    std::size_t close = text.find('\'', p + 1);
    if (close == std2::string_view::npos) return .none;
    value made = .text(std2::string(text.substr(p + 1, close - p - 1)));
    *cursor = close + 1;
    return .some(std2::rc<value>(rel made));
  }

  if (p < end && unit_at(text, p) == '[') {
    std2::vector<std2::rc<value>> items{};
    ++p;
    for (;;) {
      p = skip_space(text, p);
      if (p >= end) return .none;
      if (unit_at(text, p) == ']') break;
      std::size_t q = p;
      std2::optional<std2::rc<value>> item = parse_value(text, ^q);
      if (item.is_none()) return .none;
      mut items.push_back((rel item).or_panic());
      p = skip_space(text, q);
      if (p < end && unit_at(text, p) == ',') ++p;
    }
    *cursor = p + 1;
    return .some(make_list(rel items));
  }

  std::size_t n = 0;
  while (p + n < end) {
    char c = unit_at(text, p + n);
    if (c == ';' || c == ',' || c == ']' || c == ' ') break;
    ++n;
  }
  if (n == 0) return .none;
  std2::string_view token = text.substr(p, n);
  if (token.contains(".")) {
    std2::expected<double, std2::parse_error> r = std2::parse<double>(token);
    if (r.is_err()) return .none;
    value made = .real((rel r).or_panic());
    *cursor = p + n;
    return .some(std2::rc<value>(rel made));
  }
  std2::expected<long, std2::parse_error> r = std2::parse<long>(token);
  if (r.is_err()) return .none;
  value made = .integer((rel r).or_panic());
  *cursor = p + n;
  return .some(std2::rc<value>(rel made));
}

// Defines every "name=value" in the text, separated by ';'. Returns how many
// were defined, or the first error. [2] The arena that held each name until
// define copied it is gone: the name is a view of the input text.
inline std2::expected<int, error> parse(table^ t, std2::string_view text) safe {
  std::size_t end = text.size();
  std::size_t p = 0;
  int count = 0;
  for (;;) {
    p = skip_space(text, p);
    if (p >= end) break;
    std::size_t eq = text.find('=', p);
    if (eq == std2::string_view::npos) return .err(error::invalid);
    std2::string_view name = text.substr(p, eq - p).trim_end();
    std::size_t q = eq + 1;
    std2::optional<std2::rc<value>> v = parse_value(text, ^q);
    if (v.is_none()) return .err(error::invalid);
    std2::expected<std::size_t, error> defined = define(t, name, (rel v).or_panic());
    if (defined.is_err()) return .err((rel defined).err_or_panic());
    ++count;
    p = skip_space(text, q);
    if (p < end && unit_at(text, p) == ';') ++p;
  }
  return .ok(count);
}

inline std2::string name_of(const table^ t, std2::optional<std::size_t> id) safe {
  return match (id) -> std2::string {
    .some(key) => match (t->symbols.get(key)) -> std2::string {
      .some(s) => cpy s->name;
      .none => std2::string("-");
    };
    .none => std2::string("-");
  };
}

inline void print_symbol(const table^ t, const symbol^ s) safe {
  std2::string line = cpy s->name;
  mut line.append(" (");
  mut line.append(kind_name(*s->val));
  mut line.append(", weight ");
  mut line.append(std2::to_string(weight(*s->val)).str());
  mut line.append(", after ");
  mut line.append(name_of(t, s->parent).str());
  mut line.append(") = ");
  print_value(*s->val, ^line);
  std2::println(line.str());
}

// [14] The variable-length array of pointers sorted with qsort: a vector of
// (name, id) pairs, which sort by name.
inline void print_sorted(const table^ t) safe {
  std2::vector<std2::pair<std2::string, std::size_t>> order{};
  const [std2::map_entry<std::size_t, symbol>; dyn]^ entries = t->symbols.entries();
  for (std::size_t i = 0; i < (*entries)~length; ++i)
    mut order.push_back(std2::pair<std2::string, std::size_t>(cpy entries[i].value.name, entries[i].key));
  std2::sort(mut order.slice());
  for (std::size_t i = 0; i < order.size(); ++i) {
    match (t->symbols.get(order[i].second)) {
      .some(s) => print_symbol(t, s);
      .none => void();
    };
  }
}

inline void count_defines(const symbol^ s, const std2::cell<int>^ count) safe {
  count.set(count.get() + 1);
}

// [15] The overlapping memmove: erase moves the rest of the text down.
inline void strip_char(std2::string^ text, char c) safe {
  for (;;) {
    std::size_t hit = text.find(c);
    if (hit == std2::string::npos) break;
    mut text.erase(hit, 1);
  }
}
