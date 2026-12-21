// Hard C migration fixture, stage 2: Inputs/symtab.c as Safe C++
// (Inputs/symtab-safe.h). Same output as the C program. The one bug of the C
// program that is still expressible at run time, using a symbol after it is
// removed, finds nothing instead of reading freed memory.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s --check-prefix=OUT
// RUN: %t stale-id | FileCheck %s --check-prefix=STALE

#include <cstring>

#include "Inputs/symtab-safe.h"

// The feature is per file: the header turned it on for itself only.
#feature on safety

// OUT: parsed 5, hook saw 5, error 0
// OUT-NEXT: dims (list, weight 3, after title) = [3,4,5]
// OUT-NEXT: nested (list, weight 5, after dims) = [1,['a','bc'],2.5]
// OUT-NEXT: ratio (real, weight 1, after width) = 2.5
// OUT-NEXT: title (text, weight 11, after ratio) = 'hello world'
// OUT-NEXT: width (int, weight 1, after -) = 42
// OUT-NEXT: dims refs 2
// OUT-NEXT: alias refs 1, after nested
// OUT-NEXT: title without l: heo word
// OUT-NEXT: lookup of an int: -1, error ENOENT
// OUT-NEXT: bad name: -1, error EILSEQ
// OUT-NEXT: bits of 2.5: 4004000000000000
// OUT-NEXT: list of one shared int: weight 2, refs 2
// OUT-NEXT: symbols 5

std2::optional<std2::rc<value>> value_of(const table^ t, std::size_t id) safe {
  return match (t->symbols.get(id)) -> std2::optional<std2::rc<value>> {
    .some(s) => .some(cpy s->val);
    .none => .none;
  };
}

std2::optional<std::size_t> parent_of(const table^ t, std::size_t id) safe {
  return match (t->symbols.get(id)) -> std2::optional<std::size_t> {
    .some(s) => s->parent;
    .none => .none;
  };
}

const char* error_name(error e) safe {
  if (e == error::not_found) return "ENOENT";
  if (e == error::bad_name) return "EILSEQ";
  return "other";
}

std::size_t first_item_refs(const value^ v) safe {
  return match (*v) -> std::size_t {
    .list(items) => items[0].strong_count();
    .integer(_) => 0;
    .real(_) => 0;
    .text(_) => 0;
  };
}

int main(int argc, char** argv) safe {
  unsafe { bool stale = argc > 1 && std::strcmp(argv[1], "stale-id") == 0; }

  std2::cell<int> defined(0);
  table t(count_defines, ^const defined);

  std2::expected<int, error> n = parse(
      ^t, "width=42; ratio = 2.5;title='hello world';dims=[3,4,5];nested=[1,['a','bc'],2.5]");
  int errors = n.is_err() ? 1 : 0;
  unsafe { printf("parsed %d, hook saw %d, error %d\n", (rel n).unwrap_or(-1), defined.get(), errors); }
  unsafe { fflush(stdout); }
  print_sorted(t);

  // One value shared by two symbols.
  std::size_t dims = find(t, "dims").or_panic();
  std2::rc<value> shared = value_of(t, dims).or_panic();
  define(^t, "alias", rel shared);
  unsafe { printf("dims refs %zu\n", value_of(t, dims).or_panic().strong_count() - 1); }
  undefine(^t, dims);
  std::size_t alias = find(t, "alias").or_panic();
  std2::string after = name_of(t, parent_of(t, alias));
  unsafe {
    printf("alias refs %zu, after %.*s\n", value_of(t, alias).or_panic().strong_count() - 1,
           (int)after.size(), after.data());
  }

  std2::expected<std2::string, error> title = lookup_text(t, "title");
  if (title.is_ok()) {
    std2::string copy = (rel title).or_panic();
    strip_char(^copy, 'l');
    unsafe { printf("title without l: %.*s\n", (int)copy.size(), copy.data()); }
  }
  std2::expected<std2::string, error> width = lookup_text(t, "width");
  int width_result = width.is_err() ? -1 : 0;
  unsafe { printf("lookup of an int: %d, error %s\n", width_result, error_name((rel width).err_or_panic())); }

  std2::expected<int, error> bad = parse(^t, "bad name=1");
  int bad_result = bad.is_err() ? -1 : 0;
  unsafe { printf("bad name: %d, error %s\n", bad_result, error_name((rel bad).err_or_panic())); }
  unsafe { printf("bits of 2.5: %016llx\n", (unsigned long long)real_bits(2.5)); }

  value three_value = .integer(3);
  std2::rc<value> three(rel three_value);
  std2::vector<std2::rc<value>> items{};
  mut items.push_back(cpy three);
  mut items.push_back(rel three);
  std2::rc<value> made = make_list(rel items);
  unsafe { printf("list of one shared int: weight %ld, refs %zu\n", weight(*made), first_item_refs(*made)); }
  unsafe { printf("symbols %zu\n", t.symbols.size()); }

  // C: a pointer to a symbol that outlives the symbol. An id can be kept,
  // and looking it up afterwards finds nothing.
  if (stale) {
    std::size_t width_id = find(t, "width").or_panic();
    undefine(^t, width_id);
    // STALE: stale id found 0
    unsafe { printf("stale id found %d\n", (int)t.symbols.contains_key(width_id)); }
  }
  return 0;
}
