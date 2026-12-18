// What may be shared between threads: a shared_mutex hands out shared
// borrows of its value to several threads at once, so it is sync only when
// the value is both send and sync; a mutex gives one thread at a time
// access, so send is enough. A lock guard is never sent, and is shared only
// when the value may be.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only %s

#feature on safety
#include <std2.h>

static_assert(std2::mutex<int>~is_sync);
static_assert(std2::mutex<std2::cell<int>>~is_sync);
static_assert(!(std2::mutex<std2::rc<int>>~is_sync));

static_assert(std2::shared_mutex<int>~is_sync);
static_assert(std2::shared_mutex<std2::atomic<int>>~is_sync);
static_assert(!(std2::shared_mutex<std2::cell<int>>~is_sync));
static_assert(!(std2::shared_mutex<std2::rc<int>>~is_sync));
static_assert(std2::shared_mutex<std2::cell<int>>~is_send);

static_assert(!(std2::mutex<int>::lock_guard~is_send));
static_assert(std2::mutex<int>::lock_guard~is_sync);
static_assert(!(std2::mutex<std2::cell<int>>::lock_guard~is_sync));
static_assert(!(std2::shared_mutex<int>::lock_guard~is_send));
static_assert(std2::shared_mutex<int>::shared_lock_guard~is_sync);
static_assert(!(std2::shared_mutex<std2::cell<int>>::shared_lock_guard~is_sync));
