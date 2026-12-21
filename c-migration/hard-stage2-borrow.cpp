// Hard C migration fixture, stage 2: the lifetime bugs of the C program do
// not compile against Inputs/symtab-safe.h. Each function below is one of
// the bug modes of Inputs/symtab.c (or the nearest thing that can still be
// written), and each is followed by the version that is accepted.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#include "Inputs/symtab-safe.h"

// The feature is per file: the header turned it on for itself only.
#feature on safety

// [1] "iterate-delete": removing symbols while walking them. The walk
// borrows the table's symbols, so the table can't be changed during it.
void iterate_delete() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen);
  parse(^t, "a=1;b=2");
  const [std2::map_entry<std::size_t, symbol>; dyn]^ entries = t.symbols.entries(); // expected-note {{shared borrow of 't.symbols' created here}}
  for (std::size_t i = 0; i < (*entries)~length; ++i)
    undefine(^t, entries[i].key); // expected-error {{cannot mutably borrow 't' while it is borrowed}} expected-note {{borrow later used here, through 'entries'}}
}

// Accepted: collect the ids, end the walk, then remove.
void collect_then_delete() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen);
  parse(^t, "a=1;b=2");
  std2::vector<std::size_t> ids{};
  {
    const [std2::map_entry<std::size_t, symbol>; dyn]^ entries = t.symbols.entries();
    for (std::size_t i = 0; i < (*entries)~length; ++i)
      mut ids.push_back(entries[i].key);
  }
  for (std::size_t i = 0; i < ids.size(); ++i)
    undefine(^t, ids[i]);
}

// [2] "stale-arena": a name kept while the storage it points into is reused.
// The C arena handed out pointers that a reset silently invalidated, which
// no sanitizer saw. Here a name is a view of the text it was cut from, and
// the text can't be changed while the view is in use.
std::size_t stale_name() safe {
  std2::string text("width=42");
  std2::string_view name = text.str().substr(0, 5); // expected-note {{shared borrow of 'text' created here}}
  mut text.clear(); // expected-error {{cannot mutably borrow 'text' while it is borrowed}}
  return name.size(); // expected-note {{borrow later used here, through 'name'}}
}

// Accepted: a name that must outlive the text is a copy.
std::size_t copied_name() safe {
  std2::string text("width=42");
  std2::string name(text.str().substr(0, 5));
  mut text.clear();
  return name.size();
}

// [5] "use-after-undefine": a borrow of a symbol held across its removal.
std::size_t use_after_undefine() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen);
  parse(^t, "width=42");
  std::size_t id = find(t, "width").or_panic();
  const symbol^ w = t.symbols.get(id).or_panic(); // expected-note {{shared borrow of 't.symbols' created here}}
  undefine(^t, id); // expected-error {{cannot mutably borrow 't' while it is borrowed}}
  return w->name.size(); // expected-note {{borrow later used here, through 'w'}}
}

// Accepted: keep the id. Looking it up afterwards finds nothing (the STALE
// run of hard-stage2-safe.cpp).
bool id_after_undefine() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen);
  parse(^t, "width=42");
  std::size_t id = find(t, "width").or_panic();
  undefine(^t, id);
  return t.symbols.contains_key(id);
}

// [7] The callback's context. In C it was a void* that nothing tied to the
// object it pointed at. The table carries the lifetime of its context, so
// the context can't be dropped while the table may still call the hook...
void context_dropped() safe {
  std2::cell<int> seen(0);
  table t(count_defines, ^const seen); // expected-note {{shared borrow of 'seen' created here}}
  drp seen; // expected-error {{cannot drop 'seen' while it is borrowed}}
  parse(^t, "a=1"); // expected-note {{borrow later used here, through 't'}}
}

// ...and a table can't be returned from the scope of its context.
table/static context_escapes() safe {
  std2::cell<int> seen(0);
  return table(count_defines, ^const seen); // expected-error {{'seen' goes out of scope while it is still borrowed}} expected-note {{shared borrow of 'seen' created here}}
}
