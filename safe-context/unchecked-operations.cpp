// Operations that rely on something the compiler doesn't check are unsafe in a
// safe context.
//
// RUN: %safecxx -std=c++23 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety

namespace std { enum class align_val_t : decltype(sizeof 0) {}; }

int a1(int* p) safe { return __atomic_load_n(p, 0); } // expected-error {{an atomic operation through a pointer is unsafe in a safe context}}
void a2(int* p) safe { __atomic_store_n(p, 1, 0); } // expected-error {{an atomic operation through a pointer is unsafe in a safe context}}
int a3(int* p) safe { return __sync_fetch_and_add(p, 1); } // expected-error {{calling '__sync_fetch_and_add_4', which is not 'safe', is unsafe in a safe context}}
int a4(int* p) safe { unsafe { return __atomic_load_n(p, 0); } }

int v1(__builtin_va_list ap) safe { return __builtin_va_arg(ap, int); } // expected-error {{reading an argument passed through '...' is unsafe in a safe context}}

struct flexible { int n; int a[]; };
extern const int unknown[];
int s1(const flexible^ f, int i) safe { return f->a[i]; } // expected-error {{subscripting an array whose length isn't part of its type is unsafe in a safe context}}
int s2(int i) safe { return unknown[i]; } // expected-error {{naming 'unknown' is unsafe in a safe context: it has no initializer in this translation unit so far, so it could be used before it is initialized}} // expected-error {{subscripting an array whose length isn't part of its type is unsafe in a safe context}}
int s3(int i) safe { int a[3] = {}; return a[i]; }
int s4(int n, int i) safe { int a[n]; return 0; } // expected-error {{declaring a variable-length array is unsafe in a safe context}}
int s5(const flexible^ f, int i) safe { unsafe { return f->a[i]; } }

int u1(int x) safe { [[assume(x > 3)]]; return x; } // expected-error {{an assumption that nothing checks is unsafe in a safe context}}
int u2(int x) safe { __builtin_assume(x > 3); return x; } // expected-error {{calling '__builtin_assume', which is not 'safe', is unsafe in a safe context}}
void u3([int; 8]^ a, const [int; 8]^ b) safe {
#pragma clang loop vectorize(assume_safety) // expected-error {{an assumption that nothing checks is unsafe in a safe context}}
  for (int i = 0; i < 8; ++i) (*a)[i] = (*b)[i];
}
void u4([int; 8]^ a, const [int; 8]^ b) safe {
#pragma clang loop vectorize(enable)
  for (int i = 0; i < 8; ++i) (*a)[i] = (*b)[i];
}

int target(const int^ b) safe;
int t1(const int^ b) safe { int x = 1; [[clang::musttail]] return target(^const x); } // expected-error {{a 'musttail' call, which ends the lifetimes of local variables before it, is unsafe in a safe context}}

void release(int* p);
void release_safe(int* p) safe;
int c1() safe { int x __attribute__((cleanup(release))) = 1; return x; } // expected-error {{a construct that the borrow checker does not follow yet is unsafe in a safe context}}
int c2() safe { int x __attribute__((cleanup(release_safe))) = 1; return x; } // expected-error {{a construct that the borrow checker does not follow yet is unsafe in a safe context}}

struct [[gnu::packed]] packed { char c; int n; packed^ self(self^) safe; char d[2]; };
struct part { int n; int get() const safe { return n; } };
struct [[gnu::packed]] nested { char c; part p; };
struct aligned { char c; int n [[gnu::packed]]; int m; };
int k1() safe { packed p{1, 2}; int^ b = ^p.n; return *b; } // expected-error {{borrowing a member of a packed class, which may not be aligned for its type, is unsafe in a safe context}}
int k2(nested n) safe { return n.p.get(); } // expected-error {{borrowing a member of a packed class, which may not be aligned for its type, is unsafe in a safe context}}
int k3(nested^ n) safe { const int^ b = ^const n->p.n; return *b; } // expected-error {{borrowing a member of a packed class, which may not be aligned for its type, is unsafe in a safe context}}
int k4(aligned a) safe { const int^ b = ^const a.n; return *b; } // expected-error {{borrowing a member of a packed class, which may not be aligned for its type, is unsafe in a safe context}}
int k5(aligned a) safe { const int^ b = ^const a.m; return *b; }
int k6() safe { packed p{1, 2}; char^ b = ^p.c; char^ c = ^p.d[1]; packed^ q = ^p; p.n = 3; return p.n; }

struct small { int n; };
small* n1() safe { return new (std::align_val_t(3)) small{1}; } // expected-error {{calling allocation function 'operator new', which is not 'safe', is unsafe in a safe context}}
small* n2() safe { return new small{1}; }

[[gnu::naked]] int m1() safe { } // expected-error {{safe function 'm1' can reach its end without returning a value}}
[[gnu::naked]] void m2() safe { unsafe { asm("ret"); } }

struct cache { mutable int hits; int n; };
struct outer { cache c; };
int b1(const outer^ o) safe {
  return match (*o) { [c] => ({ c.hits = 1; 0; }); }; // expected-error {{naming a mutable member of a const object is unsafe in a safe context}}
}
int b2() safe { const cache x{1, 2}; auto [h, n] = cpy x; return h; }
int b3() safe { const auto [h, n] = cache{1, 2}; return h; } // expected-error {{naming a mutable member of a const object is unsafe in a safe context}}
