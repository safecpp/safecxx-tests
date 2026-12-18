// send and sync: [[unsafe::send(cond)]] / [[unsafe::sync(cond)]] on classes,
// with conditions that depend on template parameters; the derivation from
// subobjects (bases, members, lambda captures, a class that borrows itself);
// 'T~is_send' / 'T~is_sync' on simple, qualified, template, decltype and
// pack types (in folds); 'impl<T, std2::send>'; and printing.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s 2>/dev/null | FileCheck %s

#feature on safety

namespace std2 {
interface send {};
interface sync {};
}

struct [[unsafe::send(false)]] NotSend {};
struct [[unsafe::sync(false)]] NotSync {};
struct [[unsafe::send, unsafe::sync(1 + 1 == 2)]] Both { int* p; };

// CHECK: static_assert(int~is_send);
static_assert(int~is_send);
// CHECK: static_assert(!NotSend~is_send);
static_assert(!NotSend~is_send);
static_assert(NotSend~is_sync && NotSync~is_send && !NotSync~is_sync);
static_assert(Both~is_send && Both~is_sync);
static_assert(impl<Both, std2::send> && !impl<NotSend, std2::send>);

// Derivation from bases and members.
struct Derived : NotSync { int x; };
static_assert(Derived~is_send && !Derived~is_sync);
struct HasPointer { int* p; };
static_assert(!HasPointer~is_send && !HasPointer~is_sync);
struct HasFunctionPointer { void (*f)(); };
static_assert(HasFunctionPointer~is_send);
struct Node/(a) { int v; const Node/a^/a next; };
static_assert(Node~is_send && Node~is_sync);
struct BorrowsNotSync/(a) { const NotSync^/a r; };
static_assert(!BorrowsNotSync~is_send && !BorrowsNotSync~is_sync);
static_assert([NotSend; 2]~is_sync && ![NotSend; 2]~is_send);

// Conditions that depend on template parameters, as std2's cell types do.
template<class T>
struct [[unsafe::send(T~is_send), unsafe::sync(false)]] Cell { T value; };
// CHECK: struct {{\[\[}}unsafe::send(T~is_send)
static_assert(Cell<int>~is_send && !Cell<int>~is_sync);
static_assert(!Cell<NotSend>~is_send);

namespace ns { template<class T> struct Box { T value; }; }
static_assert(ns::Box<int>~is_send && !ns::Box<int*>~is_send);
static_assert(!ns::Box<Cell<int>>~is_sync);

template<class... Ts>
constexpr bool all_send = (Ts~is_send && ...);
static_assert(all_send<int, Both> && !all_send<int, NotSend>);

template<class T>
constexpr bool sendable = impl<T, std2::send>;
static_assert(sendable<int> && !sendable<int*>);

void lambdas() {
  int x = 1;
  auto by_value = [x] { return x; };
  auto by_reference = [&x] { return x; };
  static_assert(decltype(by_value)~is_send);
  static_assert(!decltype(by_reference)~is_send);
}

// expected-no-diagnostics
