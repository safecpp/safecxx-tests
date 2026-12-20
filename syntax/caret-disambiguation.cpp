// Parsing of ^ in the safety dialect: borrow declarator vs XOR, the ^^ token
// in a type, and ^^ in an expression (C++26 reflection; a borrow of a borrow
// must be spelled "^ ^x").
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

using T = int;

void declarator_vs_xor() safe {
  int x = 1;
  T ^ b = ^x;      // T names a type: declaration of borrow b.
  int y = x ^ 3;   // x names a variable: XOR.
  (void)b;
  (void)y;
}

void borrow_of_borrow() safe {
  int x = 1;
  int^ a = ^x;
  int^^ aa = ^a;   // "^^" in a type splits into two borrow declarators.
  int^^ ab = ^ ^x; // A borrow of the borrow temporary '^x'.
  (void)aa;
  (void)ab;
}
