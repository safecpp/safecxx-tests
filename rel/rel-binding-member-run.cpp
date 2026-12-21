// 'rel' and 'drp' of a member subobject of a match binding's payload, where
// the member's type has a destructor. The variable that owns the payload
// then no longer destroys it; what is left of the payload is destroyed when
// the arm is left, member by member, without the members that were ended.
// An arm that ends no member leaves the payload to its owner, as before.
// Drops are counted, so a leak or a double drop fails the run.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety
#include <std2.h>

int live = 0;
int order[8] {};
int dropped = 0;

struct counted {
  int v;
  explicit counted(int v) safe : v(v) { unsafe { ++live; } }
  counted(const counted^ rhs) safe : v(rhs->v) { unsafe { ++live; } }
  ~counted() safe {
    unsafe {
      --live;
      if (dropped < 8) order[dropped] = v;
      ++dropped;
    }
  }
};

int live_count() safe { unsafe { return live; } }
void reset_order() safe { unsafe { dropped = 0; } }
int dropped_count() safe { unsafe { return dropped; } }
int dropped_at(int i) safe { unsafe { return order[i]; } }

struct pair2 {
  counted a;
  counted b;
};

struct triple {
  counted a;
  counted b;
  counted c;
};

void check(bool ok, int line) safe {
  if (!ok) unsafe {
    printf("check failed on line %d\n", line);
    abort();
  }
}
#define CHECK(x) check((x), __LINE__)

// From a temporary operand: the member is taken, the other member is
// destroyed when the arm is left.
int take_first(std2::optional<pair2> o) safe {
  return match (rel o) -> int {
    .some(p) => {
      counted a = rel p.a;
      check(live_count() == 2, __LINE__);
      a.v;
    };
    .none => 0;
  };
}

// From a named operand that outlives the match.
int take_second_named() safe {
  std2::optional<pair2> o = .some(pair2{counted(1), counted(2)});
  int got = match (o) -> int {
    .some(p) => {
      counted b = rel p.b;
      b.v;
    };
    .none => 0;
  };
  // The payload's rest was destroyed with the arm; o no longer owns it.
  check(live_count() == 0, __LINE__);
  return got;
}

// Two members taken; only the third is left to destroy.
int take_two(std2::optional<triple> o) safe {
  return match (rel o) -> int {
    .some(t) => {
      counted a = rel t.a;
      counted c = rel t.c;
      a.v + c.v;
    };
    .none => 0;
  };
}

// drp ends the member at once.
void drop_member(std2::optional<pair2> o) safe {
  match (rel o) {
    .some(p) => {
      reset_order();
      drp p.b;
      check(dropped_count() == 1 && dropped_at(0) == 2, __LINE__);
    };
    .none => { };
  };
}

// The member is taken on one path through the arm only.
int maybe_take(std2::optional<pair2> o, bool take) safe {
  return match (rel o) -> int {
    .some(p) => {
      int r = 0;
      if (take) {
        counted a = rel p.a;
        r = a.v;
      }
      r;
    };
    .none => 0;
  };
}

// Another arm matches: the payload is not reached and its owner destroys
// it as usual.
choice shape {
  pair(pair2),
  other(counted)
};

int other_arm(shape s) safe {
  return match (rel s) -> int {
    .pair(p) => {
      counted a = rel p.a;
      a.v;
    };
    .other(c) => c.v;
  };
}

int main() safe {
  check(take_first(.some(pair2{counted(7), counted(8)})) == 7, __LINE__);
  check(live_count() == 0, __LINE__);

  check(take_second_named() == 2, __LINE__);
  check(live_count() == 0, __LINE__);

  reset_order();
  check(take_two(.some(triple{counted(1), counted(2), counted(3)})) == 4,
        __LINE__);
  check(live_count() == 0, __LINE__);

  drop_member(.some(pair2{counted(1), counted(2)}));
  check(live_count() == 0, __LINE__);

  check(maybe_take(.some(pair2{counted(5), counted(6)}), true) == 5, __LINE__);
  check(live_count() == 0, __LINE__);
  check(maybe_take(.some(pair2{counted(5), counted(6)}), false) == 0, __LINE__);
  check(live_count() == 0, __LINE__);

  check(other_arm(.other(counted(9))) == 9, __LINE__);
  check(live_count() == 0, __LINE__);
  check(other_arm(.pair(pair2{counted(4), counted(5)})) == 4, __LINE__);
  check(live_count() == 0, __LINE__);

  // The case std2 hit: a key taken out of a map_entry in an arm.
  std2::optional<std2::map_entry<std2::string, std2::string>> e =
      .some(std2::map_entry<std2::string, std2::string>(std2::string("k"),
                                                         std2::string("v")));
  std2::string key = match (rel e) -> std2::string {
    .some(entry) => rel entry.key;
    .none => std2::string();
  };
  check(key.str() == "k", __LINE__);

  unsafe { printf("ok\n"); }
  return 0;
}
