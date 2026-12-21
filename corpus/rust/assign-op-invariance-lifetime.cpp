// A compound assignment that stores borrows into its left operand ties the
// operand's lifetime to theirs (the operand is mutably borrowed, so its
// lifetime parameter is invariant): adding borrows of a per-iteration
// string to an accumulator that outlives the loop is rejected.
//
// Rust's HashMap<&'l str, usize> becomes std2::map<std2::str/l, unsigned
// long>, AddAssign an operator+= taking self^, split_whitespace() a split
// at " ", and the closure in add_assign a for loop. The entry API becomes
// get_mut and insert. add_assign walks the map with next() because a
// range-for over a map whose keys carry a lifetime fails inside std2 (the
// make_iter impl of slice_iterator can't infer its result's lifetime).
// rustc reports the borrow in split_whitespace(); this compiler reports the
// drop of line at the end of each iteration; its "later used" note points
// at the borrow itself rather than at a use of acc. Without the += the
// file compiles cleanly.
//
// Translated from rust-lang/rust tests/ui/borrowck/assign-op-invariance-lifetime.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-mut, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void panics() safe;

int main() safe {
  panics();
}

struct Counter/(l) {
  std2::map<std2::str/l, unsigned long> map;

  void operator+=(self^, Counter/l rhs) safe {
    auto it = rhs.map.iter();
    for (;;) {
      std2::optional<const std2::map_entry<std2::str/l, unsigned long>^> next = mut it.next();
      if (next.is_none()) break;
      const std2::map_entry<std2::str/l, unsigned long>^ e = (rel next).or_panic();
      unsigned long count = match(mut self->map.get_mut(e->key)) -> unsigned long {
        .some(c) => *c;
        .none => 0ul;
      };
      mut self->map.insert(e->key, count + e->value);
    }
  }
};

/// Often crashes, if not prints invalid strings.
void panics() safe {
  Counter acc { std2::map<std2::str, unsigned long>{} };
  std2::vector<std2::string> lines {};
  mut lines.push_back(std2::string("123456789"));
  mut lines.push_back(std2::string("12345678"));
  for (std2::string line : rel lines) { // expected-error {{cannot drop 'line' while it is borrowed}}
    std2::vector<std2::str> v {};
    for (std2::str piece : line.str().split(" ")) // expected-note {{shared borrow of 'line' created here}} \
                                                 // expected-note {{borrow later used here}}
      mut v.push_back(piece);
    // println!("accumulator before add_assign {:?}", acc.map);

    std2::map<std2::str, unsigned long> map {};
    for (std2::str str_ref : rel v) {
      unsigned long count = match(mut map.get_mut(str_ref)) -> unsigned long {
        .some(c) => *c;
        .none => 0ul;
      };
      mut map.insert(str_ref, count + 1);
    }
    Counter cnt2 { rel map };
    mut acc += rel cnt2;
    // println!("accumulator after add_assign {:?}", acc.map);
    // line gets dropped here but references are kept in acc.map
  }
}
