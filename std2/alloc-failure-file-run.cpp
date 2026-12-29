// The functions of file and std2::filesystem that return an errno value
// return ENOMEM when memory runs out, where they used to panic: file::open,
// read_to_end, read_to_string, read_line from standard input, and the
// functions of std2::filesystem. Both operators new are replaced here so
// that std2's allocations and the standard library's can each be made to
// fail, and the program must end normally.
//
// Nothing here allocates while allocations fail except the function under
// test.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: mkdir -p %t.dir && touch %t.dir/one %t.dir/two
// RUN: printf 'abc\ndef\n' | %t %t.data %t.dir

#include <cstdlib>
#include <new>

static bool fail_std = false;   // the standard library's allocations
static bool fail_std2 = false;  // std2's, which don't throw

void* operator new(std::size_t n) {
  if (fail_std) throw std::bad_alloc();
  void* p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
  return fail_std2 ? nullptr : std::malloc(n ? n : 1);
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

#feature on safety
#include <std2.h>
#include <std2/filesystem.h>
#include <cassert>
#include <cerrno>
#include <cstring>

using namespace std2;

// The caller's side, handled with a match: the error, or 0.
template<class T>
int error_of(expected<T, int> r) safe {
  return match (rel r) -> int {
    .ok(_)  => 0;
    .err(e) => e;
  };
}

void files(string_view path) {
  {
    file out = file::open(path, "wb").or_panic();
    assert(mut out.write_text("h\xc3\xa9llo, file").or_panic() == 12);
  }

  // No memory for the path.
  fail_std2 = true;
  int no_open = error_of(file::open(path, "rb"));
  fail_std2 = false;
  assert(no_open == ENOMEM);

  // Open, and then no memory for what is read.
  file in = file::open(path, "rb").or_panic();
  fail_std2 = true;
  int no_bytes = error_of(mut in.read_to_end());
  int no_text = error_of(mut in.read_to_string());
  fail_std2 = false;
  assert(no_bytes == ENOMEM && no_text == ENOMEM);

  // With memory again, the same file reads whole.
  assert(mut in.seek(0).or_panic() == 0);
  assert(mut in.read_to_string().or_panic() == "h\xc3\xa9llo, file");
  assert(mut in.seek(0).or_panic() == 0);
  assert(mut in.read_to_end().or_panic().size() == 12);
}

void whole_files(string_view path) {
  fail_std2 = true;
  int no_bytes = error_of(filesystem::read(path));
  int no_text = error_of(filesystem::read_to_string(path));
  fail_std2 = false;
  assert(no_bytes == ENOMEM && no_text == ENOMEM);
  assert(filesystem::read(path).or_panic().size() == 12);
  assert(filesystem::read_to_string(path).or_panic() == "h\xc3\xa9llo, file");
}

void paths_and_directories(string_view path, string_view directory) {
  // The standard library's part: its paths and its directory iterator.
  fail_std = true;
  int no_size = error_of(filesystem::file_size(path));
  int no_listing = error_of(filesystem::read_directory(directory));
  int no_deep_listing = error_of(filesystem::read_directory_recursive(directory));
  int no_canonical = error_of(filesystem::canonical(path));
  fail_std = false;
  assert(no_size == ENOMEM && no_listing == ENOMEM && no_deep_listing == ENOMEM);
  assert(no_canonical == ENOMEM);

  // std2's part: the strings and the vector they are returned in.
  fail_std2 = true;
  int no_entries = error_of(filesystem::read_directory(directory));
  int no_current = error_of(filesystem::current_path());
  int no_resolved = error_of(filesystem::canonical(path));
  fail_std2 = false;
  assert(no_entries == ENOMEM && no_current == ENOMEM && no_resolved == ENOMEM);

  // With memory again, they work.
  assert(filesystem::file_size(path).or_panic() == 12);
  assert(filesystem::read_directory(directory).or_panic().size() == 2);
  assert(!filesystem::current_path().or_panic().empty());
  assert(!filesystem::canonical(path).or_panic().empty());
  // An error that isn't about memory is still its own.
  assert(error_of(filesystem::file_size("/no/such/file/here")) == ENOENT);
}

void standard_input() {
  // No memory for the first character: it is lost, the rest is still there.
  fail_std2 = true;
  int no_line = error_of(read_line());
  fail_std2 = false;
  assert(no_line == ENOMEM);
  assert(read_line().or_panic().or_panic() == "bc");
  assert(read_line().or_panic().or_panic() == "def");
  assert(read_line().or_panic().is_none());
}

int main(int argc, char** argv) {
  assert(argc == 3);
  string_view path(slice_from_raw_parts(argv[1], std::strlen(argv[1])));
  string_view directory(slice_from_raw_parts(argv[2], std::strlen(argv[2])));
  files(path);
  whole_files(path);
  paths_and_directories(path, directory);
  standard_input();
}
