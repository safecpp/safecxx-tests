// Deleting a pointer to an incomplete type wouldn't call its destructor.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=off -DOFF %s

#ifndef OFF
#feature on safety
#include <std2.h>
#endif

struct incomplete; // expected-note 2 {{forward declaration of 'incomplete'}} \
                   // off-note {{forward declaration of 'incomplete'}}

void f(incomplete* p) {
  delete p; // expected-error {{cannot delete pointer to incomplete type 'incomplete'}} \
            // off-warning {{deleting pointer to incomplete type 'incomplete'}}
}

#ifndef OFF
std2::box<incomplete> make() safe;
void g() safe {
  auto b = make(); // expected-note {{in instantiation of member function 'std2::box<incomplete>::~box' requested here}}
  // expected-error@*:* {{cannot delete pointer to incomplete type 'incomplete'}}
}
#endif
