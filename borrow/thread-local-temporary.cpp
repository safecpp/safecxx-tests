// A temporary whose lifetime a thread_local borrow extends has thread storage
// duration itself, so the borrow can't be kept.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct T { int a; T(int x) safe : a(x) { } };
thread_local const T^ kept = T(2); // expected-error {{a temporary has thread storage duration, so a borrow of it must end before the initialization is complete}} \
                                   // expected-note {{the borrow could reach another thread and be used after this thread has ended and destroyed the temporary}}
