// -Wunreachable-code: an arm that leaves the match, and 'return?', aren't
// dead code; a match after a jump, and what follows a jump in
// an arm or a match that no arm completes, are.
//
// REQUIRES: safecxx-choice
// RUN: %safecxx -std=c++20 -fsyntax-only -Wunreachable-code -Xclang -verify %s

#feature on safety

choice opt { none, [[safety::unwrap]] some(int); };
void call() safe;

int jumps(opt o) safe {
  match (o) {
    .some(v) => { return v; }
    .none => return 0;
  };
}

int loop(opt o) safe {
  int n = 0;
  while (true) {
    match (o) {
      .some(v) => n += v;
      .none => break;
    };
  }
  return n;
}

opt propagate(opt o) safe {
  const int v = return? o;
  return .some(v + 1);
}

int dead(opt o) safe {
  match (o) {
    .some(v) => {
      return v;
      call(); // expected-warning {{code will never be executed}}
    }
    .none => return 0;
  };
}

int after(opt o) safe {
  match (o) {
    .some(v) => return v;
    .none => return 0;
  };
  call(); // expected-warning {{code will never be executed}}
  return 5;
}

int whole(opt o) safe {
  return 1;
  match (o) { // expected-warning {{code will never be executed}}
    .some(v) => return v;
    .none => return 0;
  };
}

int written(int a) {
  ({ return a; }); // expected-warning {{code will never be executed}}
}
