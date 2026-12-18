// Naming an alternative of a choice object ('c.alt', 'p->alt') is its
// payload, read without checking that the alternative is the active one, as
// a member of a union is. That makes it an unsafe operation: safe code reads
// a payload through 'match'. It is what a C tagged union's 'v->member'
// becomes while the code that checks the tag by hand is still being ported.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fno-exceptions -DRUN %s -o %t.exe
// RUN: %t.exe

#feature on safety

struct pt { int x; int y; };
choice value { default none, num(int), point(pt), flag };

#ifndef RUN
int in_safe(const value^ v) safe {
  return v->num; // expected-error {{naming an alternative of a choice object, which reads its payload unchecked, is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}
int no_payload(const value^ v) safe {
  unsafe { return v->flag; } // expected-error {{choice alternative 'flag' has no payload to name}}
}
choice holds_ref { default none, ref(int &) };
int reference_payload(const holds_ref^ v) safe {
  unsafe { return v->ref; } // expected-error {{choice alternative 'ref' has a reference payload, which only 'match' can read}}
}
#endif

int read(const value^ v) safe {
  unsafe { return v->num; }
}
int read_field(const value^ v) safe {
  unsafe { return v->point.x + v->point.y; }
}
void write(value^ v, int n) safe {
  unsafe { v->num = n; }
}

int main() safe {
  value a = .num(4);
  if (read(^const a) != 4) return 1;
  write(^a, 9);
  int seen = match (a) -> int { .num(n) => n; _ => -1; };
  if (seen != 9) return 2;
  value b = .point(pt{2, 3});
  if (read_field(^const b) != 5) return 3;
  unsafe { b.point.x = 10; }
  if (read_field(^const b) != 13) return 4;
  return 0;
}
