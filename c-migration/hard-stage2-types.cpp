// Hard C migration fixture, stage 2: the type bugs of the C program do not
// compile against Inputs/symtab-safe.h.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#include "Inputs/symtab-safe.h"

// The feature is per file: the header turned it on for itself only.
#feature on safety

// [3] "wrong-member": reading the member that the tag doesn't name. Naming
// an alternative reads its payload without looking at the tag, which is
// unsafe; the safe way to the contents is a match on the tag.
std::size_t wrong_member(const value^ v) safe {
  return v->text.size(); // expected-error {{naming an alternative of a choice object, which reads its payload unchecked, is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// [9] The C table of function pointers had one row per tag and nothing
// checked that every tag had a row. A match that leaves an alternative out
// is rejected.
long weight_incomplete(const value^ v) safe {
  return match (*v) -> long { // expected-error {{match is not exhaustive: pattern '.list(_)' is not covered}}
    .integer(_) => 1L;
    .real(_) => 1L;
    .text(s) => static_cast<long>(s.size());
  };
}

// [10] Type punning. Copying the bytes of one object into another is not
// safe, so it can't be done outside an unsafe block; the header's real_bits
// has the program's only one.
std::uint64_t pun(double d) safe {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &d, sizeof(bits)); // expected-error {{calling 'memcpy', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  return bits;
}
