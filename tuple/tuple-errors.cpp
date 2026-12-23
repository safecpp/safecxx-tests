// Tuple element types must be complete, non-abstract object types or
// references. Naming such a tuple type is allowed; the error comes when the
// tuple must be complete.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Incomplete; // expected-note {{forward declaration of 'Incomplete'}}
struct Abstract { virtual void f() = 0; }; // expected-note {{unimplemented pure virtual method 'f' in 'Abstract'}}

using V = (void, int);
using Fn = (int, int());
using I = (Incomplete, int);
using A = (int, Abstract);
V *pv;
I *pi;

V v;   // expected-error {{tuple element 0 cannot have void type 'void'}} \
       // expected-note {{in instantiation of template class '(void, int)' requested here}}
Fn fn; // expected-error {{tuple element 1 cannot have function type 'int ()'}} \
       // expected-note {{in instantiation of template class '(int, int ())' requested here}}
I i;   // expected-error {{tuple element 0 has incomplete type 'Incomplete'}} \
       // expected-note {{in instantiation of template class '(Incomplete, int)' requested here}}
A a;   // expected-error {{tuple element 1 has abstract type 'Abstract'}} \
       // expected-note {{in instantiation of template class '(int, Abstract)' requested here}}

// References and borrows are allowed.
int x, y;
(int &, int ^) refs { &x, ^y };
static_assert(sizeof((int &, char)) == 2 * sizeof(void *));
