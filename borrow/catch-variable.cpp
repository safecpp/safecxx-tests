// A handler's variable is initialized from the exception.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void use(int);
struct pair { int a, b; };

void handlers() {
  try {
    throw 1;
  } catch (int e) {
    use(e);
  } catch (std2::string_view s) {
    std2::println(s);
  } catch (const pair &p) {
    use(p.a);
  } catch (pair p) {
    pair q = rel p; // expected-note {{'p' relocated here}}
    use(p.b); // expected-error {{cannot use 'p.b' of type 'int' after it was relocated}}
  }
}

int function_handler() try { return 1; } catch (int e) { return e; }

// Each time round the loop, the handler has a new value.
void loop(int n) {
  while (n--) {
    try {
      throw 1;
    } catch (pair p) {
      drp p;
    }
  }
}
