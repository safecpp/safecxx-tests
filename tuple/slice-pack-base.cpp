// A slice of a tuple is itself a pack, so the tuple it is taken from can't
// contain a pack that is still to be expanded.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

template<class... Ts> void each((Ts, int)... ts) {
  int x[] = { (ts.[0:1])... }; // expected-error {{the sliced expression cannot contain an unexpanded parameter pack}}
}
template<class... Ts> void inside((int, int) t, Ts... ts) {
  (void)(t, ts).[0:1]; // expected-error {{the sliced expression cannot contain an unexpanded parameter pack}}
}
