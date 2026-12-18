// Translated from rust-lang/rust library/std/tests/thread.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 1 of the file's 5 tests is translated. Duration::new(u64::MAX, 0) is the
// longest std2 duration, the largest count of nanoseconds. Not translated:
//   - std2 has no such function: sleep_until, available_parallelism.
//   - thread-local storage: thread_local_containing_const_statements,
//     thread_local_hygeiene.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include <cstdint>

#include "../unit/Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;

void sleeper(std2::arc<std2::mutex<bool>> t_finished) safe {
  std2::this_thread::sleep_for(chrono::nanoseconds(0x7fffffffffffffffLL));
  auto guard = t_finished->lock();
  *mut guard = true;
}

// The spawned thread is never joined and sleeps past the end of the test.
void sleep_very_long() safe {
  std2::arc<std2::mutex<bool>> finished(std2::mutex<bool>(false));
  std2::arc<std2::mutex<bool>> t_finished = cpy finished;
  {
    std2::thread t(sleeper, rel t_finished);
  }
  std2::this_thread::sleep_for(chrono::milliseconds(100));
  CHECK_EQ(*finished->lock(), false);
}

int main() safe {
  sleep_very_long();
  return 0;
}
