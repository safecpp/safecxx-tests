// An interface template: from<int> and from<short> are different interfaces,
// and one type implements each separately. The interface is named with its
// arguments wherever an interface can be named: in an impl, a constraint, a
// qualified call, 'dyn' and as an argument of 'impl<X, I>'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

template<class T> struct box1 { T v; };

template<class T>
interface from {
  static self_type from(T value) safe;
  // A default method.
  static self_type twice(T value) safe { return self_type::from(value); }
};

impl long : from<int> {
  static long from(int v) safe override { return v; }
};
impl long : from<short> {
  static long from(short v) safe override { return v + 1000; }
};

static_assert(impl<long, from<int>>);
static_assert(impl<long, from<short>>);
static_assert(!impl<long, from<char>>);
static_assert(!impl<int, from<int>>);

// The arguments of the interface can depend on those of the type.
template<class T>
impl box1<T> : from<T> {
  static box1<T> from(T v) safe override { return box1<T>{ rel v }; }
};
static_assert(impl<box1<int>, from<int>>);
static_assert(impl<box1<box1<long>>, from<box1<long>>>);
static_assert(!impl<box1<int>, from<long>>);

template<class To, class From>
requires(impl<To, from<From>>)
To into(From x) safe {
  return impl<To, from<From>>::from(rel x);
}

template<class To, class From>
constexpr bool can_into = requires(From x) { into<To>(x); };
static_assert(can_into<long, int> && can_into<long, short> && !can_into<long, char>);

// The arguments are deduced: any_size is made from every type.
struct any_size { unsigned long size; };
template<class T>
impl any_size : from<T> {
  static any_size from(T) safe override { return any_size{ sizeof(T) }; }
};
static_assert(impl<any_size, from<int>> && impl<any_size, from<box1<char>>>);

// The more specialized impl is chosen.
template<class T>
impl any_size : from<T*> {
  static any_size from(T*) safe override { return any_size{ 0 }; }
};

// Methods, several parameters, a default argument and a value parameter.
template<class R, class A = R, int Bias = 0>
interface callable {
  R call(const self^, A a) safe;
  int bias(const self^) safe { return Bias; }
};

struct adder { int n; };
impl adder : callable<int> {
  int call(const self^, int a) safe override { return a + self->n; }
};
impl adder : callable<long, int, 5> {
  long call(const self^, int a) safe override { return a - self->n; }
};

// A constraint on a parameter, alone, on a pack, and with a parameter that is
// declared earlier.
template<callable<int> F>
int apply(const F^ f, int x) safe { return f.callable<int>::call(x); }
template<callable<int>... Fs>
int count(const Fs^... fs) safe { return sizeof...(Fs); }
template<class A, from<A> To>
To convert(A a) safe { return impl<To, from<A>>::from(a); }

template<class T>
concept applies = requires(const T^ t) { apply(t, 1); };
static_assert(applies<adder> && !applies<int>);

// A qualified call in a template.
template<class F, class A>
long call_with(const F^ f, A a) safe { return f.callable<long, A, 5>::call(a); }

// An alias names the interface too.
using int_callable = callable<int>;
struct twice { };
impl twice : int_callable {
  int call(const self^, int a) safe override { return a * 2; }
};
static_assert(impl<twice, callable<int>> && impl<adder, int_callable>);

// dyn, where the interface is written with its arguments.
int apply_dyn(const dyn callable<int>^ f, int x) safe {
  return f.callable<int>::call(x);
}
template<class R>
R apply_dyn_t(const dyn callable<R>^ f, R x) safe {
  return f.callable<R>::call(x);
}

// In a namespace and in a class template.
namespace ns {
  template<class T> interface make { static T make() safe; };
}
struct seven { };
impl seven : ns::make<int> { static int make() safe override { return 7; } };
template<ns::make<int> T> int made() safe { return impl<T, ns::make<int>>::make(); }

template<class T>
struct lib {
  template<class U>
  interface pair_with { static int size() safe { return sizeof(T) + sizeof(U); } };
};
impl seven : lib<char>::pair_with<char> { };
static_assert(impl<seven, lib<char>::pair_with<char>>);
static_assert(!impl<seven, lib<char>::pair_with<int>>);

// A method with the name of its interface.
interface clone {
  self_type clone(const self^) safe;
};
impl int : clone { int clone(const self^) safe override { return *self; } };

int main() safe {
  if (impl<long, from<int>>::from(3) != 3) return 1;
  if (impl<long, from<short>>::from((short)1) != 1001) return 2;
  if (impl<box1<int>, from<int>>::from(4).v != 4) return 3;
  if (into<long>(5) != 5) return 4;
  if (into<long>((short)5) != 1005) return 5;
  if (into<box1<long>>(6L).v != 6) return 6;
  if (into<any_size>(box1<char>{ 'a' }).size != 1) return 7;
  if (into<any_size>((int*)nullptr).size != 0) return 8;
  adder a{ 10 };
  if (apply(a, 1) != 11) return 9;
  if (a.callable<long, int, 5>::call(11) != 1) return 10;
  if (a.callable<long, int, 5>::bias() != 5 || a.callable<int>::bias() != 0) return 11;
  if (call_with(a, 30) != 20) return 12;
  twice t{ };
  if (count(a, t) != 2) return 13;
  if (apply(t, 4) != 8) return 14;
  if (convert<int, long>(9) != 9) return 15;
  if (apply_dyn(a, 1) != 11 || apply_dyn(t, 1) != 2) return 16;
  if (apply_dyn_t<int>(^const a, 2) != 12) return 17;
  if (made<seven>() != 7) return 18;
  if (impl<seven, lib<char>::pair_with<char>>::size() != 2) return 19;
  int n = 21;
  if (n.clone::clone() != 21) return 20;
  return 0;
}
