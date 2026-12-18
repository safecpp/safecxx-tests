// An unsafe-block does not open a scope: names declared in it are visible
// after it, and objects declared in it are destroyed with the enclosing block.
// 'unsafe' can also prefix a condition or a mem-initializer.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -fexperimental-new-constant-interpreter %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s | FileCheck %s --check-prefix=PRINT
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s | FileCheck %s --check-prefix=DUMP
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - %s | FileCheck %s --check-prefix=CODEGEN
// expected-no-diagnostics

#feature on safety

bool legacy();

// Names declared in an unsafe-block are visible after it.
constexpr int visible_after() {
  unsafe { int x = 4; }
  return x;
}
static_assert(visible_after() == 4);

// PRINT-LABEL: constexpr int visible_after() {
// PRINT-NEXT:    unsafe {
// PRINT-NEXT:        int x = 4;
// PRINT-NEXT:    }
// PRINT-NEXT:    return x;
// DUMP: FunctionDecl {{.*}} visible_after
// DUMP: UnsafeStmt
// DUMP-NEXT: DeclStmt
// DUMP-NEXT: VarDecl {{.*}} x 'int'

// Objects declared in an unsafe-block live until the enclosing block ends.
struct Flag {
  bool *destroyed;
  constexpr ~Flag() { *destroyed = true; }
};
constexpr bool lives_until_enclosing_block_ends() {
  bool destroyed = false;
  {
    unsafe { Flag f{&destroyed}; }
    if (destroyed)
      return false;
  }
  return destroyed;
}
static_assert(lives_until_enclosing_block_ends());

// Template instantiation keeps the unsafe-block and its declarations.
template <typename T> constexpr T in_template(T v) {
  unsafe { T y = v + 1; }
  return y;
}
static_assert(in_template(1) == 2);

// An unsafe-block can be the body of a control statement.
constexpr int as_substatement(bool b) {
  if (b) unsafe { return 1; }
  return 0;
}
static_assert(as_substatement(true) == 1);

struct Foo {
  Foo() : unsafe b(legacy()) {}
  bool b;
};

template <typename T> struct Bar {
  Bar() : unsafe b(legacy()) {}
  bool b;
};
Bar<int> bar;

// A member named 'unsafe' is still an ordinary mem-initializer-id.
struct NamedUnsafe {
  NamedUnsafe() : unsafe(1), other{2} {}
  int unsafe;
  int other;
};

void conditions() {
  if (unsafe legacy()) {}
  while (unsafe legacy()) {}
  for (; unsafe legacy();) {}
  switch (unsafe 1) { default: break; }
  if (int x = 0; unsafe x == 0) {}
}

// CodeGen: the destructor of an object declared in an unsafe-block runs at
// the end of the enclosing block, after use().
struct D { ~D(); };
void use();
void codegen_lifetime() {
  unsafe { D d; }
  use();
}
// CODEGEN-LABEL: define {{.*}}@_Z16codegen_lifetimev(
// CODEGEN: {{call|invoke}} void @_Z3usev()
// CODEGEN: call void @_ZN1DD1Ev(
// CODEGEN: ret void
