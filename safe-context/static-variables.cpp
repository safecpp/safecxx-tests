// Which const variables with static or thread storage duration safe code can
// name: they are initialized before any code runs or when first used, are
// shared between threads only if they may be, and are not destroyed while
// something can still use them.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

// Ordinary C++.
struct legacy { int a = 0; constexpr legacy() { } ~legacy(); private: const char* p = nullptr; };
extern const legacy legacy_object;
const legacy legacy_defined;
struct trivial_legacy { int a = 0; constexpr trivial_legacy() { } private: const char* p = nullptr; };
constexpr trivial_legacy trivial_object{};
extern const int legacy_number;
struct empty { };
extern const empty empty_object;
template<class T> struct with_member { T member; };

#feature on safety
#include <std2.h>

// Initialized too late.
int run_time() safe;
extern const std2::box<int> later;
static const int number = run_time();
static const std2::string text("t");
static const int number_after = 1;
struct members {
  static const std2::string later;
  static inline const int computed = run_time();
  static const int constant = 1;
  static constexpr int constant2 = 2;
  static constinit const std2::atomic<int> declared;
  static int use() safe { return later.size() + 1; } // expected-error {{naming 'later' is unsafe in a safe context: it has no initializer in this translation unit so far, so it could be used before it is initialized}}
};
const std2::string members::later("l");
constinit const std2::atomic<int> members::declared(0);
template<class T> const T computed_template = T(run_time());
template<class T> const T constant_template = T(1);
template<class T> struct in_class { static const T computed; static const T constant; };
template<class T> const T in_class<T>::computed = T(run_time());
template<class T> const T in_class<T>::constant = T(1);

int early() safe {
  return *later // expected-error {{naming 'later' is unsafe in a safe context: it has no initializer in this translation unit so far}}
       + number // expected-error {{naming 'number' is unsafe in a safe context: its initializer isn't a constant expression, so it could be used before it is initialized}}
       + (int)text.size() // expected-error {{naming 'text' is unsafe in a safe context: its initializer isn't a constant expression}}
       + legacy_number // expected-error {{naming 'legacy_number' is unsafe in a safe context: it has no initializer in this translation unit so far}}
       + members::computed // expected-error {{naming 'computed' is unsafe}}
       + computed_template<int> // expected-error {{naming 'computed_template<int>' is unsafe}}
       + in_class<int>::computed; // expected-error {{naming 'computed' is unsafe}}
}
int constant() safe {
  return number_after + members::constant + members::constant2 + members::declared.load() +
         constant_template<int> + in_class<int>::constant;
}
int block() safe { unsafe { return number; } }
const std2::box<int> later(7);

// A structured binding is a name for part of a variable.
struct two { int a; int b; };
static const auto [late_a, late_b] = two{run_time(), 2};
static const auto [cell_a, cell_b] = std2::pair<int, std2::cell<int>>(1, std2::cell<int>(2));
static const auto [good_a, good_b] = two{1, 2};
static auto [mutable_a, mutable_b] = two{1, 2};
int bindings() safe {
  cell_b.set(1); // expected-error {{naming '[cell_a, cell_b]' is unsafe in a safe context: its type 'std2::pair<int, std2::cell<int>>' isn't 'sync'}}
  return late_a // expected-error {{naming '[late_a, late_b]' is unsafe in a safe context: its initializer isn't a constant expression}}
       + mutable_a // expected-error {{naming a mutable variable with static or thread storage duration is unsafe in a safe context}}
       + good_a + good_b;
}

// Shared between threads.
static const std2::cell<int> cell(0);
static const with_member<std2::cell<int>> cell_member{std2::cell<int>(0)};
choice pointer_or_number { pointer(const char*), number(int) };
static const pointer_or_number a_choice = .pointer("a");
static const std2::optional<std2::cell<int>> cell_choice = .none;
class handle {
  const char* unsafe p_;
public:
  constexpr handle(const char* p) safe : p_(p) { }
  int get(self const^) safe { return 0; }
};
class [[unsafe::sync]] shared_handle {
  const char* unsafe p_;
public:
  constexpr shared_handle(const char* p) safe : p_(p) { }
  int get(self const^) safe { return 0; }
};
static const handle not_sync("a"); // expected-note 0+ {{}}
static const shared_handle is_sync("a");
static const char* const names[] = { "a", "b" };
struct row { const char* name; int value; };
static const row table[] = { { "a", 1 }, { "b", 2 } };
constexpr std2::cell<int> constexpr_cell(0);

void shared() safe {
  cell.set(1); // expected-error {{naming 'cell' is unsafe in a safe context: its type 'std2::cell<int>' isn't 'sync', and every thread can use it}}
  cell_member.member.set(1); // expected-error {{naming 'cell_member' is unsafe in a safe context: its type 'with_member<std2::cell<int>>' isn't 'sync'}}
  constexpr_cell.set(1); // expected-error {{naming 'constexpr_cell' is unsafe in a safe context: its type 'std2::cell<int>' isn't 'sync'}}
  bool b = cell_choice.is_some(); // expected-error {{naming 'cell_choice' is unsafe in a safe context: its type 'std2::optional<std2::cell<int>>' isn't 'sync'}}
  not_sync.get(); // expected-error {{naming 'not_sync' is unsafe in a safe context: its type 'handle' isn't 'sync'}}
  static const std2::cell<int> local(0);
  local.set(1); // expected-error {{naming 'local' is unsafe in a safe context: its type 'std2::cell<int>' isn't 'sync'}}
  static const std2::rc<int> counted(1);
  auto copy = cpy counted; // expected-error {{naming 'counted' is unsafe in a safe context: its type 'std2::rc<int>' isn't 'sync'}}
  // Safe code can copy a pointer but not follow it.
  int n = is_sync.get() + table[1].value + trivial_object.a +
          match (a_choice) -> int { .pointer(p) => 0; .number(i) => i; };
  const char* p = names[0];
}

// Destroyed too early.
static const std2::string always_text [[clang::always_destroy]]("t");
thread_local const std2::string thread_text("t");
struct has_destructor { int n = 0; constexpr has_destructor() safe { } ~has_destructor() safe { } };
thread_local const has_destructor thread_object;
static const has_destructor object;
static const has_destructor always [[clang::always_destroy]];
thread_local const has_destructor never [[clang::no_destroy]];
void destroyed() safe {
  int n = always.n; // expected-error {{naming 'always' is unsafe in a safe context: it is destroyed when the program exits, and could be used after that}}
  n += legacy_defined.a; // expected-error {{naming 'legacy_defined' is unsafe in a safe context: it is destroyed when the program exits}}
  n += legacy_object.a; // expected-error {{naming 'legacy_object' is unsafe in a safe context: it is destroyed when the program exits}}
  n += thread_text.size(); // expected-error {{naming 'thread_text' is unsafe in a safe context: it is destroyed when its thread ends, and could be used after that}}
  n += thread_object.n; // expected-error {{naming 'thread_object' is unsafe in a safe context: it is destroyed when its thread ends}}
  thread_local const std2::string in_function("t");
  n += in_function.size(); // expected-error {{naming 'in_function' is unsafe in a safe context: it is destroyed when its thread ends}}
  n += object.n + never.n;
}

// Accepted: what replaces them.
static const std2::lazy_lock<std2::string> lazy([]() safe { return std2::string("t"); });
static const std2::mutex<int> locked(0);
static const std2::shared_mutex<int> locked_shared(0);
static const std2::atomic<int> atomic(0);
static const std2::atomic_flag flag{};
static const std2::condition_variable condition{};
static const std2::once_flag once{};
static const std2::once_lock<std2::string> set_once{};
static const std2::optional<int> none = .none;
static const std2::optional<int> some = .some(1);
static const std2::string_view view = "text";
thread_local const std2::cell<int> thread_cell(0);
thread_local const std2::local_key<std2::string> key([]() safe { return std2::string("t"); });

int accepted() safe {
  static const std2::string in_function("t");
  static const int computed = run_time();
  thread_local const int thread_computed = run_time();
  empty e = empty_object;
  auto guard = locked.lock();
  auto shared_guard = locked_shared.lock_shared();
  std2::call_once(^const once, []() safe { });
  condition.notify_all();
  flag.clear();
  thread_cell.set(1);
  return (int)lazy.get()->size() + *guard + *shared_guard + ++atomic + (int)in_function.size() +
         computed + thread_computed + (set_once.get().is_some() ? 1 : 0) + (int)view.size() +
         (none.is_some() || some.is_some() ? 1 : 0) +
         key.with([](const std2::string^ s) safe { return (int)s->size(); });
}
