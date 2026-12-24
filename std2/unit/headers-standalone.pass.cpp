// Each part of std2 can be included on its own, and <std2/core.h> stays
// clear of the standard headers that are expensive to include: it is the
// part for code that watches its build time. The check of which standard
// headers were pulled in reads libstdc++'s include guards, so it only runs
// there. No part declares the POSIX functions of <unistd.h>, whose names, such
// as write, a program may use for its own.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -DPART_CORE %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPART_SYNC %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPART_FORMAT %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPART_INTEROP %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPART_FILESYSTEM %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DPART_ALL %s

#feature on safety

enum names { write, pipe, link };

#if defined(PART_CORE)
#include <std2/core.h>

#if defined(__GLIBCXX__)
#if defined(_GLIBCXX_FORMAT) || defined(_GLIBCXX_CHRONO) || defined(_GLIBCXX_STRING) || \
    defined(_GLIBCXX_MEMORY) || defined(_GLIBCXX_THREAD) || defined(_GLIBCXX_MUTEX) || \
    defined(_GLIBCXX_VECTOR) || defined(_GLIBCXX_CONDITION_VARIABLE)
#error "<std2/core.h> includes a heavy standard header"
#endif
#endif

int use() safe {
  std2::vector<std2::string> v{};
  mut v.push_back(std2::string("a"));
  std2::map<int, int> m{};
  mut m.insert(1, 2);
  std2::optional<int> o = .some(3);
  auto now = std2::chrono::steady_clock::now();
  std2::println(v[0].str());
  return static_cast<int>(v.size()) + *m.get(1).or_panic() + (rel o).or_panic();
}

#elif defined(PART_SYNC)
#include <std2/sync.h>

#if defined(__GLIBCXX__)
#if defined(_GLIBCXX_FORMAT) || defined(_GLIBCXX_CHRONO)
#error "<std2/sync.h> includes <format> or <chrono>"
#endif
#endif

int use() safe {
  std2::arc<std2::mutex<int>> shared(std2::mutex<int>(1));
  std2::atomic<int> n(2);
  std2::this_thread::yield();
  auto g = shared->lock();
  return *g + n.load();
}

#elif defined(PART_FORMAT)
#include <std2/format.h>

int use() safe {
  std2::string s = std2::format("{} {}", 1, std2::string_view("two"));
  std2::println("{}", s);
  return static_cast<int>(s.size());
}

#elif defined(PART_INTEROP)
#include <std2/interop.h>

void use(const std::string^ s) safe { std2::println(s); }

#elif defined(PART_FILESYSTEM)
#include <std2/filesystem.h>

bool use() safe { return std2::filesystem::exists("a"); }

#else
#include <std2.h>

int use() safe {
  std2::arc<int> a(1);
  std2::string s = std2::format("{}", *a);
  return static_cast<int>(s.size());
}
#endif
