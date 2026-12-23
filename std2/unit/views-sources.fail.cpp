// What string_view's pieces, join and the views of views-sources.pass.cpp
// reject: pieces that outlive the text, items that aren't text, copies of
// what can't be copied, and types that aren't integers.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using sv = std2::string_view;
namespace views = std2::views;

void split_outlives() safe {
  sv piece("x");
  {
    std2::string s("a=b");
    piece = s.str().split_once("=").or_panic().second;
  } // expected-error {{cannot drop 's' while it is borrowed}}
  std2::println(piece);
}

void words_outlive() safe {
  std2::string s("a b");
  auto words = s.str().split_whitespace();
  mut s.push(U'c'); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut words.next();
}

void join_numbers() safe {
  std2::join(views::iota(0, 3), ","); // expected-error {{no matching function for call to 'join'}}
}

void single_outlives() safe {
  auto one = views::empty<const int^>();
  {
    int x = 1;
    one = views::single(^const x);
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  mut one.next();
}

void repeat_mutable() safe {
  int x = 1;
  views::repeat(^x, 2); // expected-error {{no matching function for call to 'repeat'}}
}

void slide_mutable() safe {
  std2::vector<int> v{1, 2, 3};
  views::slide(mut v.iter(), 2); // expected-error {{no matching function for call to 'slide'}}
}

void iota_float() safe {
  views::iota(0.5, 2.5); // expected-error {{no matching function for call to 'iota'}}
}
