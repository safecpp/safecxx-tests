// Which std2 types may be sent to another thread (send) and which may be
// shared between threads (sync). Each line is a guarantee: a `!` line is
// what keeps a data race out of safe code.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only %s

#feature on safety
#include <std2.h>

struct plain { int x; double y; };

#define SEND(...) static_assert(impl<__VA_ARGS__, std2::send>)
#define NOT_SEND(...) static_assert(!impl<__VA_ARGS__, std2::send>)
#define SYNC(...) static_assert(impl<__VA_ARGS__, std2::sync>)
#define NOT_SYNC(...) static_assert(!impl<__VA_ARGS__, std2::sync>)

// Values without pointers are both.
SEND(int); SYNC(int);
SEND(plain); SYNC(plain);
SEND(std2::string); SYNC(std2::string);
SEND(std2::chrono::duration); SYNC(std2::chrono::duration);
SEND(std2::optional<int>); SYNC(std2::optional<int>);
SEND(std2::pair<int, std2::string>); SYNC(std2::pair<int, std2::string>);

// Raw pointers are neither.
NOT_SEND(int*); NOT_SYNC(int*);

// A shared borrow goes where the value may be shared; a mutable borrow goes
// where the value may be sent.
SEND(const int^); SYNC(const int^);
SEND(int^);
NOT_SEND(const std2::cell<int>^);
SEND(std2::cell<int>^);

// box owns its value and follows it.
SEND(std2::box<int>); SYNC(std2::box<int>);
NOT_SEND(std2::box<std2::rc<int>>); NOT_SYNC(std2::box<std2::rc<int>>);
NOT_SYNC(std2::box<std2::cell<int>>);

// Interior mutability without synchronization is not shared.
SEND(std2::cell<int>); NOT_SYNC(std2::cell<int>);
NOT_SYNC(std2::unsafe_cell<int>);
NOT_SYNC(std2::ref_cell<int>);

// rc counts without atomics: it stays on its thread, and so do its weak
// references.
NOT_SEND(std2::rc<int>); NOT_SYNC(std2::rc<int>);
NOT_SEND(std2::rc<int>::weak); NOT_SYNC(std2::rc<int>::weak);

// arc is both when its value is both, and its weak references follow it.
SEND(std2::arc<int>); SYNC(std2::arc<int>);
SEND(std2::arc<int>::weak); SYNC(std2::arc<int>::weak);
NOT_SEND(std2::arc<std2::cell<int>>); NOT_SYNC(std2::arc<std2::cell<int>>);
NOT_SEND(std2::arc<std2::cell<int>>::weak);
NOT_SEND(std2::arc<std2::rc<int>>);

// Atomics are shared; that is their purpose.
SYNC(std2::atomic<int>); SEND(std2::atomic<int>);
SYNC(std2::atomic_flag); SEND(std2::atomic_flag);

// A mutex makes a value that can be sent into one that can be shared.
SEND(std2::mutex<int>); SYNC(std2::mutex<int>);
SYNC(std2::mutex<std2::cell<int>>);
NOT_SEND(std2::mutex<std2::rc<int>>); NOT_SYNC(std2::mutex<std2::rc<int>>);
SEND(std2::shared_mutex<int>); SYNC(std2::shared_mutex<int>);
NOT_SYNC(std2::shared_mutex<std2::rc<int>>);

// A guard is released by the thread that locked.
NOT_SEND(std2::mutex<int>::lock_guard);
NOT_SEND(std2::shared_mutex<int>::lock_guard);
NOT_SEND(std2::shared_mutex<int>::shared_lock_guard);

SEND(std2::thread); SYNC(std2::thread);
SEND(std2::condition_variable); SYNC(std2::condition_variable);
SEND(std2::once_flag); SYNC(std2::once_flag);
SEND(std2::latch); SYNC(std2::latch);

// std2's containers are send and sync when what they hold is.
SEND(std2::vector<int>); SYNC(std2::vector<int>);
SEND(std2::deque<int>); SYNC(std2::deque<int>);
SEND(std2::map<int, int>); SYNC(std2::map<int, int>);
SEND(std2::unordered_map<int, int>);
SEND(std2::mutex<std2::vector<int>>); SYNC(std2::mutex<std2::vector<int>>);
NOT_SEND(std2::vector<std2::rc<int>>); NOT_SYNC(std2::vector<std2::rc<int>>);
NOT_SYNC(std2::vector<std2::cell<int>>);
NOT_SEND(std2::map<int, std2::rc<int>>);

int main() safe { return 0; }
