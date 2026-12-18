// 'impl<T, I>' is a bool wherever a condition is: directly in 'if',
// 'if constexpr', 'while' and the conditional operator, alone or in a larger
// expression. 'impl<T, I>::' still begins a qualified name there.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe

#feature on safety

interface named {
  int id(const self^) safe;
  static int count() safe;
};
struct S {};
impl S : named {
  int id(const self^) safe override { return 7; }
  static int count() safe override { return 2; }
};

template<class T> int id_or_zero(const T^ t) safe {
  if constexpr (impl<T, named>)
    return t.named::id();
  else
    return 0;
}

template<class T> int negated() safe {
  if constexpr (!impl<T, named>)
    return 1;
  return 0;
}

template<class T> int combined() safe {
  if constexpr (impl<T, named> && sizeof(T) == 1)
    return impl<T, named>::count();
  return -1;
}

int main() safe {
  S s{};
  int i = 0;
  if (id_or_zero(^const s) != 7) return 1;
  if (id_or_zero(^const i) != 0) return 2;
  if (negated<S>() != 0 || negated<int>() != 1) return 3;
  if (combined<S>() != 2 || combined<int>() != -1) return 4;

  int hits = 0;
  if (impl<S, named>) ++hits;
  if (impl<int, named>) hits += 10;
  if (impl<S, named>::count() == 2) ++hits;
  while (impl<int, named>) { hits += 100; break; }
  hits += impl<S, named> ? 1 : 50;
  return hits == 3 ? 0 : 5;
}
