// Without #feature on safety, "safe" and "unsafe" are not keywords, so
// existing code that uses them as names keeps compiling.
// REQUIRES: safecxx
// RUN: %safecxx -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

int safe = 1;
int unsafe(int x) { return x; }

struct S {
  bool safe;
  void unsafe();
};

int use() { return safe + unsafe(2); }
