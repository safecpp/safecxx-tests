// '^' forms a borrow wherever safety is enabled, so blocks cannot be used
// there even when -fblocks is on.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fblocks -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=noblocks %s
// noblocks-no-diagnostics

#feature on safety // expected-warning {{'^' forms a borrow where '#feature on safety' is in effect; blocks can't be used there although -fblocks is enabled}}

int x = 1;
int^ b = ^x;
