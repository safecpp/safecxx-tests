// Interface and impl declarations: associated types, methods with defaults,
// impls of a class, of a template family and of a builtin type, impls in a
// namespace, 'impl<T, I>' as a bool and as a scope, and 'impl' and
// 'interface' as ordinary names.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s | FileCheck %s

#feature on safety

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

// CHECK: interface IPrint {
// CHECK-NEXT: typename item_type;
// CHECK-NEXT: item_type get(this const self_type ^self) safe;
interface IPrint {
  typename item_type;
  item_type get(const self^) safe;
  int twice(const self^) safe { return 2; }
};

struct Foo { int x; };

// CHECK: impl Foo : IPrint {
// CHECK-NEXT: using item_type = int;
// CHECK-NEXT: int get(this const Foo ^self) safe override {
impl Foo : IPrint {
  using item_type = int;
  int get(const self^) safe override { return self->x; }
};

template<class T>
struct Box { T x; };

// CHECK: template <class T> impl Box<T> : IPrint {
template<class T>
impl Box<T> : IPrint {
  using item_type = T;
  T get(const self^) safe override { return self->x; }
};

// CHECK: static_assert(impl<Foo, IPrint>);
static_assert(impl<Foo, IPrint>);
static_assert(!impl<int, IPrint>);
static_assert(impl<Box<long>, IPrint>);
static_assert(same<impl<Box<long>, IPrint>::item_type, long>);
static_assert(same<impl<Foo, IPrint>::item_type, int>);

// An interface without members, implemented for a builtin type, inside a
// namespace.
namespace ns {
interface Marker {};
impl int : Marker {};
template<class T> impl T* : Marker {};
}
static_assert(impl<int, ns::Marker>);
static_assert(impl<const char*, ns::Marker>);
static_assert(!impl<long, ns::Marker>);

// impl<T, I> in a template.
template<class T>
constexpr bool printable = impl<T, IPrint>;
static_assert(printable<Foo> && !printable<double>);

// A dependent impl's members.
template<class T>
using item_of = typename impl<T, IPrint>::item_type;
static_assert(same<item_of<Box<char>>, char>);

// Where they name something, 'impl' and 'interface' are ordinary names.
int legacy_names() {
  int impl = 3;
  int interface = 4;
  return impl < interface;
}
struct impl_holder { int impl; };
int read_impl(impl_holder h) { return h.impl; }

// expected-no-diagnostics
