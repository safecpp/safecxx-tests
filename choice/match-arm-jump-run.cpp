// Arms of a match that return, break or continue, run: the jump goes where
// the statement says, the value returned is the one written, and every
// object is destroyed once, whether it was relocated into the returned
// value, bound by the pattern, or alive around the match.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../std2/unit/Inputs/check.h"

#feature on safety

using unit::counted;
using result = std2::expected<counted, std2::string>;

result get(int i) safe {
  if (i % 3 == 2) return .err(std2::string("bad ") + std2::to_string(i).str());
  return .ok(counted(i));
}

// Returns the sum of the first n values, or the first error.
std2::expected<int, std2::string> sum(int n) safe {
  int total = 0;
  counted around(100);
  for (int i = 0; i < n; ++i) {
    counted in_loop(200);
    counted c = match (get(i)) -> counted {
      .ok(x) => rel x;
      .err(e) => return .err(rel e);
    };
    total += c.value;
  }
  return .ok(total + around.value);
}

void returning() safe {
  CHECK_EQ(sum(2).or_panic(), 101);
  CHECK_EQ(unit::live(), 0);
  std2::string message = sum(6).err_or_panic();
  CHECK(message == std2::string("bad 2"));
  CHECK_EQ(unit::live(), 0);
}

// The value of each item before the first negative one, skipping the empty.
int scan(const std2::vector<std2::optional<int>>^ items, int^ visited) safe {
  int total = 0;
  for (const std2::optional<int>^ item : items.iter()) {
    counted in_loop(1);
    *visited += 1;
    int v = match (*item) -> int {
      .some(x) if x < 0 => break;
      .some(x) => x;
      .none => continue;
    };
    total += v;
  }
  return total;
}

void looping() safe {
  std2::vector<std2::optional<int>> items{};
  mut items.push_back(.some(1));
  mut items.push_back(.none);
  mut items.push_back(.some(5));
  mut items.push_back(.some(-1));
  mut items.push_back(.some(100));
  int visited = 0;
  CHECK_EQ(scan(^const items, ^mut visited), 6);
  CHECK_EQ(visited, 4);
  CHECK_EQ(unit::live(), 0);
}

// The payload bound by the pattern is dropped when the arm leaves without
// taking it, and a temporary operand with it.
int payload_dropped(int i) safe {
  match (get(i)) {
    .ok(x) => return x.value;
    .err(e) => return -1;
  };
}

// A match inside a match: the inner arm leaves both.
int nested(std2::optional<std2::optional<int>> o) safe {
  counted around(7);
  int v = match (o) -> int {
    .some(inner) => match (inner) -> int {
      .some(x) => x;
      .none => return -2;
    };
    .none => return -1;
  };
  return v + around.value;
}

template<class T>
std2::expected<T, std2::string> pass(std2::expected<T, std2::string> r) safe {
  T v = match (rel r) -> T {
    .ok(x) => rel x;
    .err(e) => return .err(rel e);
  };
  return .ok(rel v);
}

void others() safe {
  CHECK_EQ(payload_dropped(1), 1);
  CHECK_EQ(payload_dropped(2), -1);
  CHECK_EQ(unit::live(), 0);

  CHECK_EQ(nested(.some(.some(3))), 10);
  CHECK_EQ(nested(.some(.none)), -2);
  CHECK_EQ(nested(.none), -1);
  CHECK_EQ(unit::live(), 0);

  CHECK_EQ(pass<counted>(.ok(counted(4))).or_panic().value, 4);
  CHECK(pass<counted>(.err(std2::string("no"))).err_or_panic() == std2::string("no"));
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  returning();
  looping();
  others();
  return 0;
}
