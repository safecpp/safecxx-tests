// std2::file: writing and reading bytes and text, errors as errno values,
// rejection of text that isn't UTF-8, closing on drop; and read_line from
// standard input.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: printf 'first line\r\nsecond\n\nlast' | %t %t.data | FileCheck %s

#feature on safety
#include <std2.h>

int error_of(std2::expected<std2::file, int> f) safe {
  return match(rel f) -> int { .ok(_) => 0; .err(e) => e; };
}

int main(int argc, char** argv) safe {
  unsafe {
    const char* raw = argv[1];
    std2::string_view path(std2::slice_from_raw_parts(raw, strlen(raw)));
  }

  {
    std2::file out = std2::file::open(path, "wb").or_panic();
    std::size_t n = mut out.write_text("h\xc3\xa9llo\n").or_panic();
    std2::vector<unsigned char> bytes{};
    for (int i = 0; i < 5000; ++i) mut bytes.push_back((unsigned char)('a' + i % 26));
    std::size_t m = mut out.write(bytes.slice()).or_panic();
    std::size_t none = mut out.write(std2::subslice(bytes.slice(), 0, 0)).or_panic();
    unsafe { printf("wrote %zu %zu %zu %d\n", n, m, none, mut out.flush()); }
    // CHECK: wrote 7 5000 0 1
  }

  {
    std2::file in = std2::file::open(path, "rb").or_panic();
    std2::vector<unsigned char> head{};
    mut head.resize(7, 0);
    std::size_t n = mut in.read(mut head.slice()).or_panic();
    unsafe { printf("read %zu %d %d\n", n, head[0], head[6]); }
    // CHECK: read 7 104 10
    std2::vector<unsigned char> rest = mut in.read_to_end().or_panic();
    std::size_t at_end = mut in.read(mut head.slice()).or_panic();
    unsafe { printf("rest %zu %c %c %zu\n", rest.size(), rest[0], rest[4999], at_end); }
    // CHECK: rest 5000 a h 0
  }

  {
    std2::file in = std2::file::open(path, "r").or_panic();
    std2::string text = mut in.read_to_string().or_panic();
    unsafe { printf("text %zu %d %zu\n", text.size(), text.starts_with("h\xc3\xa9llo\n"), text.find('\n')); }
    // CHECK: text 5007 1 6
  }

  {
    std2::file out = std2::file::open(path, "w").or_panic();
    std2::vector<unsigned char> bad{};
    mut bad.push_back(0xff);
    (void)mut out.write(bad.slice());
  }
  {
    std2::file in = std2::file::open(path, "r").or_panic();
    auto text = mut in.read_to_string();
    unsafe { printf("not utf8 %d %d\n", text.is_err(), (rel text).err_or_panic() == EILSEQ); }
    // CHECK: not utf8 1 1
  }

  unsafe {
    printf("open errors %d %d %d %d %d\n", error_of(std2::file::open("/nonexistent-dir/x", "r")) == ENOENT,
           error_of(std2::file::open(path, "rw")) == EINVAL, error_of(std2::file::open("", "r")) == EINVAL,
           error_of(std2::file::open(path, "a+b")), error_of(std2::file::open(path, "x")) == EINVAL);
  }
  // CHECK: open errors 1 1 1 0 1

  for (;;) {
    std2::optional<std2::string> line = std2::read_line().or_panic();
    if (line.is_none()) break;
    std2::string l = (rel line).or_panic();
    unsafe { printf("line [%.*s]\n", (int)l.size(), l.data()); }
  }
  // CHECK: line [first line]
  // CHECK-NEXT: line [second]
  // CHECK-NEXT: line []
  // CHECK-NEXT: line [last]
  unsafe { printf("end\n"); }
  // CHECK-NEXT: end
  return 0;
}
