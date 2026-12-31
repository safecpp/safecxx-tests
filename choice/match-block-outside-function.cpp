// A block as a match arm is a statement in disguise, so it is rejected where
// there is no function to hold it. Only that error is checked: the parser
// doesn't recover well after it and reports the closing brace too.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s

#feature on safety

int block_arm = match (1) { _ => { 1 } };
// CHECK: :[[@LINE-1]]:34: error: a match arm can be a block only inside a function
