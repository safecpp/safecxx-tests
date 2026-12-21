// Recursive types through std2::box, as Rust's Box<T>: a choice list whose
// tail is a box<List>, a struct whose next link is an optional<box<Node>>,
// and a tree of vectors of itself. Each is built, walked, and dropped, and
// the counted values show that every node is dropped once.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

choice List {
  cons(unit::counted, std2::box<List>),
  nil
};

int sum(const List^ l) safe {
  return match(*l) -> int {
    .cons([^const v, ^const t]) => v->value + sum(^const **t);
    .nil => 0;
  };
}

struct Node {
  unit::counted value;
  std2::optional<std2::box<Node>> next;
};

int length(const Node^ n) safe {
  return match(n->next) -> int {
    .some(^const b) => 1 + length(^const **b);
    .none => 1;
  };
}

struct Tree {
  int value;
  std2::vector<Tree> children;
};

int total(const Tree^ t) safe {
  int s = t->value;
  for (const Tree^ c : ^const t->children) s += total(c);
  return s;
}

void list() safe {
  List l = .nil;
  for (int i = 1; i <= 4; ++i)
    l = .cons(unit::counted(i), std2::box<List>(rel l));
  CHECK_EQ(unit::live(), 4);
  CHECK_EQ(sum(^const l), 10);
}

void chain() safe {
  std2::optional<std2::box<Node>> tail = .none;
  for (int i = 0; i < 1000; ++i) {
    Node n { unit::counted(i), rel tail };
    tail = .some(std2::box<Node>(rel n));
  }
  Node head { unit::counted(-1), rel tail };
  CHECK_EQ(unit::live(), 1001);
  CHECK_EQ(length(^const head), 1001);
}

void tree() safe {
  Tree leaf1 { 2, std2::vector<Tree>() };
  Tree leaf2 { 3, std2::vector<Tree>() };
  std2::vector<Tree> kids;
  mut kids.push_back(rel leaf1);
  mut kids.push_back(rel leaf2);
  Tree root { 1, rel kids };
  CHECK_EQ(total(^const root), 6);
}

int main() safe {
  list();
  CHECK_EQ(unit::live(), 0);
  chain();
  CHECK_EQ(unit::live(), 0);
  tree();
  return 0;
}
