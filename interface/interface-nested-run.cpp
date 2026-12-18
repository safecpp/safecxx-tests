// An interface declared in a class template stands for an interface
// template: each specialization of the class has its own interface, so one
// type implements 'from<int>::conv' and 'from<short>::conv' separately. A
// template impl names the interface through a dependent qualifier
// ('from<T>::conv'), and a template names it as 'from<T>::template conv'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

template<class T> struct box1 { T v; };

template<class T>
struct from {
  interface conv {
    static self_type from(T value) safe;
    // A default method of a nested interface.
    static self_type twice(T value) safe { return self_type::from(value); }
  };
};

impl long : from<int>::conv {
  static long from(int v) safe override { return v; }
};
impl long : from<short>::conv {
  static long from(short v) safe override { return v + 1000; }
};

static_assert(impl<long, from<int>::conv>);
static_assert(impl<long, from<short>::conv>);
static_assert(!impl<long, from<char>::conv>);
static_assert(!impl<int, from<int>::conv>);

template<class T>
impl box1<T> : from<T>::conv {
  static box1<T> from(T v) safe override { return box1<T>{ rel v }; }
};

static_assert(impl<box1<int>, from<int>::conv>);
static_assert(impl<box1<box1<long>>, from<box1<long>>::conv>);
static_assert(!impl<box1<int>, from<long>::conv>);

template<class To, class From>
requires(impl<To, from<From>::template conv>)
To into(From x) safe {
  return impl<To, from<From>::template conv>::from(rel x);
}

template<class To, class From>
constexpr bool can_into = requires(From x) { into<To>(x); };
static_assert(can_into<long, int> && can_into<long, short> && !can_into<long, char>);

int main() safe {
  if (impl<long, from<int>::conv>::from(3) != 3) return 1;
  if (impl<long, from<short>::conv>::from((short)1) != 1001) return 2;
  if (impl<box1<int>, from<int>::conv>::from(4).v != 4) return 3;
  if (into<long>(5) != 5) return 4;
  if (into<long>((short)5) != 1005) return 5;
  if (into<box1<long>>(6L).v != 6) return 6;
  return 0;
}
