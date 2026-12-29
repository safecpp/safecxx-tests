// The panics of string_view's split_once, rsplit_once and replace_all with an
// empty text to look for, parse and to_digit in a base out of range, abs of
// the lowest value, and of the views iota, chunk and slide.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t split 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t rsplit 2>&1 | FileCheck %s --check-prefix=RSPLIT
// RUN: not --crash %t replace 2>&1 | FileCheck %s --check-prefix=REPLACE
// RUN: not --crash %t parse 2>&1 | FileCheck %s --check-prefix=PARSE
// RUN: not --crash %t digit 2>&1 | FileCheck %s --check-prefix=DIGIT
// RUN: not --crash %t abs 2>&1 | FileCheck %s --check-prefix=ABS
// RUN: not --crash %t iota 2>&1 | FileCheck %s --check-prefix=IOTA
// RUN: not --crash %t chunk 2>&1 | FileCheck %s --check-prefix=CHUNK
// RUN: not --crash %t slide 2>&1 | FileCheck %s --check-prefix=SLIDE
// SPLIT: split_once with an empty separator
// RSPLIT: rsplit_once with an empty separator
// REPLACE: replace_all of an empty text
// PARSE: parse in a base that is not from 2 to 36
// DIGIT: to_digit in a base that is not from 2 to 36
// ABS: abs of the lowest value of a signed type
// IOTA: views::iota went past the largest value of its type
// CHUNK: views::chunk of zero items
// SLIDE: views::slide of zero items

#feature on safety
#include <std2.h>

using sv = std2::string_view;
namespace views = std2::views;

int main() safe {
  std2::vector<sv> args = std2::args();
  if (args.size() < 2) return 0;
  sv mode = args[1];
  if (mode == "split") sv("a").split_once("");
  if (mode == "rsplit") sv("a").rsplit_once("");
  if (mode == "replace") (void)sv("a").replace_all("", "b");
  if (mode == "parse") (void)std2::parse<int>("1", 37);
  if (mode == "digit") std2::to_digit('1', 1);
  if (mode == "abs") std2::abs(-2147483647 - 1);
  if (mode == "iota")
    for (signed char c : views::iota(static_cast<signed char>(126))) { }
  if (mode == "chunk") views::chunk(views::iota(0, 3), 0);
  if (mode == "slide") views::slide(views::iota(0, 3), 0);
  return 0;
}
