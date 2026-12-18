// Classes with lifetime-parameter-lists, exported from a module.
export module classes;
#feature on safety

export struct view/(a) { const int^/a p; };
export struct two/(a, b where a : b) {
  const int^/a p;
  const int^/b q;
};
export template<class T> struct holder/(a) {
  const T^/a p;
  const T^/a get(const self^) safe { return self->p; }
};
export inline auto pick/(a)(view/a v) safe -> const int^/a { return v.p; }
