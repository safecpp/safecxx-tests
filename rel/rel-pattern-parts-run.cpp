// Relocating and dropping parts of a match's operand that patterns bind:
// members of tuples and classes, elements of arrays, and parts of the payload
// of a choice, of a variable and of a temporary. Each value is destroyed
// exactly once, whichever arm is taken; AddressSanitizer finds a value freed
// twice or not at all.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t

#feature on safety
#include <std2.h>

using std2::string;
using std2::optional;

void check(bool ok, std2::string_view what) safe {
  if (!ok) std2::panic(what);
}
#define CHECK(...) check((__VA_ARGS__), #__VA_ARGS__)

string str(const char^ c) safe {
  string s("a string long enough to be allocated ");
  mut s.push_back(*c);
  return rel s;
}
char id(const string^ s) safe { return s->str().slice()[s->size() - 1]; }

struct trio { string a, b, c; };
choice shape {
  none,
  one(string),
  two((string, string)),
  three([string; 3]),
  many(trio),
};

(string, string) make_pair() safe { return (str('p'), str('q')); }

void tuples(int how) safe {
  (string, string) t{str('a'), str('b')};
  string got = match(t) {
    [x, _] if how == 0 => rel x;
    [_, y] if how == 1 => rel y;
    [x, y] if how == 2 => { drp y; rel x; }
    _ => str('z');
  };
  CHECK(id(^const got) == (how == 0 ? 'a' : how == 1 ? 'b' : how == 2 ? 'a' : 'z'));
}

// The bindings name the parts of a temporary.
void temporaries(bool first) safe {
  string s = match(make_pair()) {
    [x, _] if first => rel x;
    [_, rel y] => rel y;
  };
  CHECK(id(^const s) == (first ? 'p' : 'q'));
  char c = first ? match(make_pair()) { [rel x, _] => id(^const x); } : 'n';
  CHECK(c == (first ? 'p' : 'n'));
  match(trio{str('1'), str('2'), str('3')}) {
    [rel a, .., rel c] => CHECK(id(^const a) == '1' && id(^const c) == '3');
  };
}

void arrays(int how) safe {
  [string; 5] a{str('0'), str('1'), str('2'), str('3'), str('4')};
  match(a) {
    [f, .., l] if how == 0 => {
      string first = rel f, last = rel l;
      CHECK(id(^const first) == '0' && id(^const last) == '4');
    }
    [_, _, m, ..] if how == 1 => { drp m; }
    [_, x, y, ..] if how == 2 => {
      string both = rel y;
      drp x;
      CHECK(id(^const both) == '2');
    }
    _ => {}
  };
  using row = [string; 2];
  [row; 2] m{row{str('a'), str('b')}, row{str('c'), str('d')}};
  if (how != 1) {
    string s = match(m) { [_, [rel c, _]] => rel c; };
    CHECK(id(^const s) == 'c');
  }
  // An element that was relocated can be given a value again.
  [string; 3] r{str('x'), str('y'), str('z')};
  string y = rel r[1];
  if (how == 2) r[1] = str('w');
  CHECK(id(^const y) == 'y');
}

char payload(shape s, int how) safe {
  return match(s) {
    .none => '-';
    .one(rel x) => id(^const x);
    .two([x, _]) if how == 0 => { string l = rel x; id(^const l); }
    .two([_, y]) => { char c = id(^const y); if (how == 1) drp y; c; }
    .three([_, .., rel z]) => id(^const z);
    .many([_, b, _]) if how != 2 => { string m = rel b; id(^const m); }
    .many(_) => '*';
  };
}

void payloads() safe {
  for (int how = 0; how < 3; ++how) {
    CHECK(payload(.none, how) == '-');
    CHECK(payload(.one(str('o')), how) == 'o');
    CHECK(payload(.two((str('l'), str('r'))), how) == (how == 0 ? 'l' : 'r'));
    CHECK(payload(.three([string; 3]{str('1'), str('2'), str('3')}), how) == '3');
    CHECK(payload(.many(trio{str('a'), str('b'), str('c')}), how) == (how == 2 ? '*' : 'b'));
  }
}

// A choice that is itself a part of something.
struct holder { string name; optional<(string, string)> pair; };
void parts_of_parts(bool take) safe {
  optional<(string, string)> pair = .some((str('l'), str('r')));
  holder h{str('h'), rel pair};
  match(h) {
    [_, .some([l, _])] if take => { string got = rel l; CHECK(id(^const got) == 'l'); }
    _ => {}
  };
  optional<string> some = .some(str('s')), none = .none;
  (optional<string>, string) t{rel some, str('t')};
  match(t) {
    [.some(s), _] if take => { string got = rel s; CHECK(id(^const got) == 's'); }
    _ => {}
  };
  CHECK(id(^const h.name) == 'h' && id(^const t.1) == 't');
  // Giving the whole a value again destroys what is left of the old one.
  h.pair = .none;
  t = (rel none, str('u'));
}

// Assigning to what a member was relocated out of, and to a whole payload.
void assignments(bool take) safe {
  ((string, string), string) t{(str('a'), str('b')), str('c')};
  if (take) drp t.0.1;
  t.0 = (str('d'), str('e'));
  CHECK(id(^const t.0.1) == 'e');

  optional<(string, string)> o = .some((str('a'), str('b')));
  match(mut o) {
    .some(p) => {
      if (take) drp p.0;
      p = (str('f'), str('g'));
      CHECK(id(^const p.0) == 'f');
    }
    .none => {}
  };
  optional<string> q = .some(str('q'));
  match(mut q) {
    .some(p) => {
      if (take) drp p;
      p = str('w');
      CHECK(id(^const p) == 'w');
    }
    .none => {}
  };
}

int main() safe {
  for (int how = 0; how < 4; ++how) {
    tuples(how);
    arrays(how);
  }
  temporaries(true);
  temporaries(false);
  payloads();
  parts_of_parts(true);
  parts_of_parts(false);
  assignments(true);
  assignments(false);
}
