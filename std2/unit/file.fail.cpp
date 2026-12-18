// A std2::file is one handle to an open file: it can't be copied or made
// from nothing, and reading and writing need it named for mutation.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void take(std2::file f) safe;

void copies(std2::file f) safe {
  std2::file g = f; // expected-error {{call to deleted constructor of 'std2::file'}}
  std2::file h = cpy f; // expected-error {{call to deleted constructor of 'std2::file'}}
  take(f); // expected-error {{call to deleted constructor of 'std2::file'}}
  take(cpy f); // expected-error {{call to deleted constructor of 'std2::file'}}
  take(rel f);
}

void from_nothing() safe {
  std2::file f; // expected-error {{no matching constructor for initialization of 'std2::file'}}
  std2::file g{}; // expected-error {{no matching constructor for initialization of 'std2::file'}}
  std2::file h(nullptr); // expected-error {{calling a private constructor of class 'std2::file'}} // expected-error {{calling constructor 'file', which is not 'safe', is unsafe in a safe context}}
}

// open reports failure in its result, which has to be looked at.
void unchecked_open() safe {
  std2::file f = std2::file::open("path", "r"); // expected-error {{no viable conversion from 'expected<file, int>' to 'std2::file'}}
}

void not_mutable(std2::file f, [unsigned char; dyn]^ buffer) safe {
  f.read(buffer); // expected-error {{no viable conversion from 'std2::file' to 'std2::file ^'}}
  f.write(buffer); // expected-error {{no viable conversion from 'std2::file' to 'std2::file ^'}}
  f.write_text("text"); // expected-error {{no viable conversion from 'std2::file' to 'std2::file ^'}}
  f.read_to_end(); // expected-error {{no viable conversion from 'std2::file' to 'std2::file ^'}}
  f.read_to_string(); // expected-error {{no viable conversion from 'std2::file' to 'std2::file ^'}}
  f.flush(); // expected-error {{no viable conversion from 'std2::file' to 'std2::file ^'}}
  mut f.flush();
}

void through_shared_borrow(const std2::file^ f) safe {
  mut f.flush(); // expected-error {{cannot initialize a parameter of type 'std2::file ^' with an rvalue of type 'const std2::file ^'}}
  mut f.write_text("text"); // expected-error {{cannot initialize a parameter of type 'std2::file ^' with an rvalue of type 'const std2::file ^'}}
}

// Reading fills bytes, so it needs a mutable slice of unsigned char.
void wrong_buffers(std2::file f, const [unsigned char; dyn]^ shared, [char; dyn]^ chars) safe {
  mut f.read(shared); // expected-error {{cannot initialize a parameter of type '[unsigned char; dyn] ^' with an lvalue of type 'const [unsigned char; dyn] ^'}}
  mut f.read(chars); // expected-error {{cannot initialize a parameter of type '[unsigned char; dyn] ^' with an lvalue of type '[char; dyn] ^'}}
  mut f.write(chars); // expected-error {{cannot initialize a parameter of type 'const [unsigned char; dyn] ^' with an lvalue of type '[char; dyn] ^'}}
  mut f.write(shared);
}
