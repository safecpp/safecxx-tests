// A block as a match arm is a statement in disguise, so it is rejected where
// there is no function to hold it. The parser skips the block and goes on
// with the next arm, so nothing after the match is misread.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

int only_arm = match (1) { _ => { 1 } }; // expected-error {{a match arm can be a block only inside a function}}
int first_arm = match (1) {
  1 => { 2 }; // expected-error {{a match arm can be a block only inside a function}}
  _ => 3;
};
int after = 0;
int uses_after() safe { return after + 1; } // expected-error {{naming a mutable variable with static or thread storage duration is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
