// lifetime-fixits.cpp with its fix-its applied (the macro case left out).
#feature on safety

auto pick/(a)(const int^/a x, const int^/a y) safe -> const int^/a { return x; }

auto pick2/(a)(const int^/a x, int^/a y) safe -> const int^/a { return x; }

struct Holder/(a) {
  const int^/a p;
  int n;
  int^/a q;
};

struct View/(a) { const int^/a r; };

struct Outer/(a) {
  View/a v;
};
