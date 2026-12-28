// A member qualified 'unsafe' is relocated as bytes, also when its type has a
// relocation constructor of its own.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -c %s -o /dev/null

#feature on safety

struct pinned { int *p; pinned(int) safe; ~pinned() safe; operator rel(pinned) safe; };
struct holder { unsafe pinned r; int z; ~holder() safe; };

int f(holder h) safe {
  holder g = rel h;
  return g.z;
}
