// The item type of an iterator with a lifetime of its own besides that of its
// items, such as a generator<string_view>: in a function template or an
// adaptor, the items have the lifetime the template argument has.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using sv = std2::string_view;

std2::generator<sv> words(sv t) safe { co_yield t; }

void consumers(sv t) safe {
  std2::vector<sv> v = std2::to_vector(words(t));
  std2::vector<sv> w = std2::to<std2::vector>(words(t));
  auto x = std2::find_if(words(t), [](const sv^ s) safe { return s->size() > 3; });
  auto y = std2::min(words(t));
}

void adaptors(sv t) safe {
  using namespace std2::views;
  auto any = [](const sv^ s) safe { return true; };
  for (sv s : filter(words(t), any)) {}
  for (sv s : take(words(t), 3)) {}
  for (sv s : drop(words(t), 3)) {}
  for (auto [i, s] : enumerate(words(t))) {}
  auto v = std2::to_vector(take(filter(words(t), any), 3));
  auto w = std2::to_vector(take_while(words(t), any));
  auto x = std2::to_vector(concat(words(t), words(t)));
}

// The items may outlive the iterator, but not what they borrow.
sv outlives_the_generator(sv t) safe {
  auto g = words(t);
  return std2::to_vector(rel g)[0];
}

void dangles() safe {
  std2::vector<sv> v{};
  {
    std2::string s("abc");
    v = std2::to_vector(words(s));
  } // expected-error {{cannot drop 's' while it is borrowed}}
  (void)v.size();
}

void changed_while_borrowed() safe {
  std2::string s("abc");
  auto v = std2::to_vector(words(s));
  mut s.append("d"); // expected-error {{cannot}}
  (void)v.size();
}
