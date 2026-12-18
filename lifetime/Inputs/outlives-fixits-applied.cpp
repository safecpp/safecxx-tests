// outlives-fixits.cpp with its fix-its applied.
#feature on safety

auto get/(a, b where b : a)(const int^/a x, const int^/b y) safe -> const int^/a {
  return y;
}

auto get2/(a, b, c where c : a, b : a)(const int^/a x, const int^/b y, const int^/c z) safe -> const int^/a {
  return y;
}

auto to_static/(a where a : static)(const int^/a x) safe -> const int^/static {
  return x;
}
