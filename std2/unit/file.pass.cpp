// std2::file (open, read, write, write_text, read_to_end, read_to_string,
// flush, closing on drop, reads and writes in either order on a file opened
// for update) and std2::read_line.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: mkdir -p %t.dir
// RUN: %t %t.dir

#include <cerrno>
#include <cstdlib>
#include <cstring>

#include "Inputs/check.h"

#feature on safety

using std2::file;

// The directory the test may write in: the one named on the command line,
// or the temporary directory when run without arguments.
std2::string directory(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : std::getenv("TMPDIR");
  if (!dir) dir = "/tmp";
  return std2::string(std2::slice_from_raw_parts(dir, std::strlen(dir)));
}

std2::string in(const std2::string^ dir, std2::string_view name) safe {
  std2::string path = cpy dir;
  mut path += "/std2-unit-file-";
  mut path += name;
  return rel path;
}

std2::vector<unsigned char> bytes_of(std2::string_view text) safe {
  std2::vector<unsigned char> v{};
  for (std::size_t i = 0; i < text.size(); ++i)
    mut v.push_back(static_cast<unsigned char>(text.slice()[i]));
  return rel v;
}

// Creates or replaces the file with the given bytes.
void put(std2::string_view path, std2::string_view text) safe {
  file f = file::open(path, "wb").or_panic();
  std2::vector<unsigned char> data = bytes_of(text);
  CHECK_EQ(mut f.write(data.slice()).or_panic(), text.size());
}

std2::string get(std2::string_view path) safe {
  file f = file::open(path, "rb").or_panic();
  return mut f.read_to_string().or_panic();
}

void open_errors(const std2::string^ dir) safe {
  std2::string missing = in(dir, "does-not-exist");
  auto r = file::open(missing.str(), "r");
  CHECK(r.is_err());
  CHECK_EQ((rel r).err_or_panic(), ENOENT);
  // A directory that doesn't exist, for writing.
  std2::string nowhere = in(dir, "no-such-dir/file");
  CHECK_EQ(file::open(nowhere.str(), "w").err_or_panic(), ENOENT);
  // Opening a directory for writing.
  CHECK_EQ(file::open(dir.str(), "w").err_or_panic(), EISDIR);
  // Arguments that never reach the operating system.
  std2::string ok = in(dir, "modes");
  CHECK_EQ(file::open(ok.str(), "").err_or_panic(), EINVAL);
  CHECK_EQ(file::open(ok.str(), "x").err_or_panic(), EINVAL);
  CHECK_EQ(file::open(ok.str(), "rw").err_or_panic(), EINVAL);
  CHECK_EQ(file::open(ok.str(), "b").err_or_panic(), EINVAL);
  CHECK_EQ(file::open(ok.str(), "r+bx").err_or_panic(), EINVAL);
  CHECK_EQ(file::open(ok.str(), "rbb").err_or_panic(), EINVAL);
  CHECK_EQ(file::open(ok.str(), "wx").err_or_panic(), EINVAL);
  CHECK_EQ(file::open(ok.str(), "R").err_or_panic(), EINVAL);
  CHECK_EQ(file::open("", "r").err_or_panic(), EINVAL);
  std2::string with_zero = in(dir, "a");
  mut with_zero.push(char32_t(0));
  mut with_zero += "b";
  CHECK_EQ(file::open(with_zero.str(), "w").err_or_panic(), EINVAL);
}

void every_mode(const std2::string^ dir) safe {
  std2::string path = in(dir, "modes");
  std2::string_view modes[12] = { "w", "wb", "w+", "w+b", "a", "ab", "a+", "a+b", "r", "rb", "r+", "r+b" };
  for (int i = 0; i < 12; ++i)
    CHECK(file::open(path.str(), modes[i]).is_ok());
}

void write_and_read(const std2::string^ dir) safe {
  std2::string path = in(dir, "write");
  {
    file f = file::open(path.str(), "wb").or_panic();
    std2::vector<unsigned char> data = bytes_of("hello ");
    CHECK_EQ(mut f.write(data.slice()).or_panic(), 6u);
    CHECK_EQ(mut f.write_text("world").or_panic(), 5u);
    // Writing nothing is fine and writes nothing.
    std2::vector<unsigned char> none{};
    CHECK_EQ(mut f.write(none.slice()).or_panic(), 0u);
    CHECK_EQ(mut f.write_text("").or_panic(), 0u);
    CHECK(mut f.flush());
  }
  file f = file::open(path.str(), "rb").or_panic();
  std2::vector<unsigned char> buffer{};
  mut buffer.resize(5, 0);
  CHECK_EQ(mut f.read(mut buffer.slice()).or_panic(), 5u);
  CHECK_EQ(buffer[0], static_cast<unsigned char>('h'));
  CHECK_EQ(buffer[4], static_cast<unsigned char>('o'));
  // A buffer with no room reads nothing and is not the end of the file.
  std2::vector<unsigned char> none{};
  CHECK_EQ(mut f.read(mut none.slice()).or_panic(), 0u);
  // A buffer larger than what is left gets what is left.
  std2::vector<unsigned char> big{};
  mut big.resize(100, 0xff);
  CHECK_EQ(mut f.read(mut big.slice()).or_panic(), 6u);
  CHECK_EQ(big[0], static_cast<unsigned char>(' '));
  CHECK_EQ(big[5], static_cast<unsigned char>('d'));
  CHECK_EQ(big[6], 0xffu);        // the rest of the buffer is untouched
  // At the end of the file.
  CHECK_EQ(mut f.read(mut big.slice()).or_panic(), 0u);
  CHECK_EQ(mut f.read(mut big.slice()).or_panic(), 0u);
}

// The file is closed, and what was written reaches it, when the object is
// dropped, without a flush.
void closes_on_drop(const std2::string^ dir) safe {
  std2::string path = in(dir, "drop");
  {
    file f = file::open(path.str(), "w").or_panic();
    mut f.write_text("buffered").or_panic();
  }
  CHECK(get(path.str()) == std2::string_view("buffered"));
  // Relocating a file moves the one handle; the new owner closes it.
  {
    file f = file::open(path.str(), "w").or_panic();
    file g = rel f;
    mut g.write_text("moved").or_panic();
  }
  CHECK(get(path.str()) == std2::string_view("moved"));
}

void flush(const std2::string^ dir) safe {
  std2::string path = in(dir, "flush");
  file f = file::open(path.str(), "w").or_panic();
  mut f.write_text("seen at once").or_panic();
  CHECK(mut f.flush());
  // Another handle sees the text while the first is still open.
  CHECK(get(path.str()) == std2::string_view("seen at once"));
  CHECK(mut f.flush());   // nothing pending
}

void truncate_and_append(const std2::string^ dir) safe {
  std2::string path = in(dir, "append");
  put(path.str(), "first");
  put(path.str(), "second");                 // "w" replaces
  CHECK(get(path.str()) == std2::string_view("second"));
  {
    file f = file::open(path.str(), "a").or_panic();
    mut f.write_text(" third").or_panic();
  }
  CHECK(get(path.str()) == std2::string_view("second third"));
  // "w" on a file that "a" may have left from an earlier run, then "a".
  std2::string fresh = in(dir, "append-new");
  put(fresh.str(), "");
  {
    file f = file::open(fresh.str(), "a").or_panic();
    mut f.write_text("new").or_panic();
  }
  CHECK(get(fresh.str()) == std2::string_view("new"));
}

void read_to_end(const std2::string^ dir) safe {
  std2::string path = in(dir, "end");
  put(path.str(), "");
  {
    file f = file::open(path.str(), "rb").or_panic();
    CHECK(mut f.read_to_end().or_panic().empty());
    CHECK(mut f.read_to_end().or_panic().empty());   // again, at the end
  }
  // Bytes of every value, more than the read loop takes in one step.
  {
    file f = file::open(path.str(), "wb").or_panic();
    std2::vector<unsigned char> data{};
    for (int i = 0; i < 10000; ++i) mut data.push_back(static_cast<unsigned char>(i % 256));
    CHECK_EQ(mut f.write(data.slice()).or_panic(), 10000u);
  }
  {
    file f = file::open(path.str(), "rb").or_panic();
    std2::vector<unsigned char> all = mut f.read_to_end().or_panic();
    CHECK_EQ(all.size(), 10000u);
    for (std::size_t i = 0; i < all.size(); ++i)
      CHECK_EQ(all[i], static_cast<unsigned char>(i % 256));
  }
  // Exactly two steps of the read loop, the first taken by a plain read.
  {
    file f = file::open(path.str(), "wb").or_panic();
    std2::vector<unsigned char> data{};
    mut data.resize(8192, 7);
    mut f.write(data.slice()).or_panic();
  }
  {
    file f = file::open(path.str(), "rb").or_panic();
    std2::vector<unsigned char> first{};
    mut first.resize(4096, 0);
    CHECK_EQ(mut f.read(mut first.slice()).or_panic(), 4096u);
    // From the middle: the rest only.
    CHECK_EQ(mut f.read_to_end().or_panic().size(), 4096u);
  }
}

void read_to_string(const std2::string^ dir) safe {
  std2::string path = in(dir, "text");
  put(path.str(), "plain é € \U0001f600\n");
  CHECK(get(path.str()) == std2::string_view("plain é € \U0001f600\n"));
  put(path.str(), "");
  CHECK(get(path.str()).empty());
  // Bytes that aren't UTF-8: a stray continuation byte, and a character cut
  // short at the end of the file.
  {
    file f = file::open(path.str(), "wb").or_panic();
    std2::vector<unsigned char> data = bytes_of("ok");
    mut data.push_back(0x80);
    mut f.write(data.slice()).or_panic();
  }
  {
    file f = file::open(path.str(), "rb").or_panic();
    CHECK_EQ(mut f.read_to_string().err_or_panic(), EILSEQ);
  }
  {
    file f = file::open(path.str(), "wb").or_panic();
    std2::vector<unsigned char> data = bytes_of("ok");
    mut data.push_back(0xe2);
    mut data.push_back(0x82);
    mut f.write(data.slice()).or_panic();
  }
  {
    file f = file::open(path.str(), "rb").or_panic();
    CHECK_EQ(mut f.read_to_string().err_or_panic(), EILSEQ);
  }
  // The same bytes read as bytes are fine.
  {
    file f = file::open(path.str(), "rb").or_panic();
    CHECK_EQ(mut f.read_to_end().or_panic().size(), 4u);
  }
}

// Reading a file opened for writing, and writing one opened for reading,
// are errors, not undefined.
void wrong_direction(const std2::string^ dir) safe {
  std2::string path = in(dir, "direction");
  put(path.str(), "content");
  {
    file f = file::open(path.str(), "a").or_panic();
    std2::vector<unsigned char> buffer{};
    mut buffer.resize(4, 0);
    CHECK(mut f.read(mut buffer.slice()).is_err());
    CHECK(mut f.read_to_end().is_err());
    CHECK(mut f.read_to_string().is_err());
  }
  {
    file f = file::open(path.str(), "r").or_panic();
    // Larger than the stream's buffer, so the write is attempted at once.
    std2::vector<unsigned char> data{};
    mut data.resize(100000, 1);
    CHECK(mut f.write(data.slice()).is_err());
  }
  CHECK(get(path.str()) == std2::string_view("content"));
}

// On a file opened for update, reads and writes can follow each other in
// any order, each at the position the one before left.
void switching_direction(const std2::string^ dir) safe {
  std2::string path = in(dir, "update");
  put(path.str(), "abcdef");
  {
    file f = file::open(path.str(), "r+b").or_panic();
    std2::vector<unsigned char> two{};
    mut two.resize(2, 0);
    CHECK_EQ(mut f.read(mut two.slice()).or_panic(), 2u);
    CHECK_EQ(two[1], static_cast<unsigned char>('b'));
    // A write straight after a read lands where the read stopped.
    CHECK_EQ(mut f.write_text("XY").or_panic(), 2u);
    // A read straight after a write starts where the write stopped.
    CHECK_EQ(mut f.read(mut two.slice()).or_panic(), 2u);
    CHECK_EQ(two[0], static_cast<unsigned char>('e'));
    CHECK_EQ(two[1], static_cast<unsigned char>('f'));
    // After a read, flush has nothing to pass.
    CHECK(mut f.flush());
  }
  CHECK(get(path.str()) == std2::string_view("abXYef"));
  // A write after a read that reached the end of the file goes at the end.
  {
    file f = file::open(path.str(), "r+").or_panic();
    CHECK(mut f.read_to_string().or_panic() == std2::string_view("abXYef"));
    CHECK_EQ(mut f.write_text("g").or_panic(), 1u);
    CHECK(mut f.read_to_end().or_panic().empty());
    CHECK_EQ(mut f.write_text("h").or_panic(), 1u);
  }
  CHECK(get(path.str()) == std2::string_view("abXYefgh"));
  // "w+": what was written, then a read at the end, then more writing.
  {
    file f = file::open(path.str(), "w+").or_panic();
    CHECK_EQ(mut f.write_text("hello").or_panic(), 5u);
    CHECK(mut f.read_to_end().or_panic().empty());
    CHECK_EQ(mut f.write_text(" world").or_panic(), 6u);
  }
  CHECK(get(path.str()) == std2::string_view("hello world"));
  // "a+": reading starts at the beginning, every write goes at the end.
  {
    file f = file::open(path.str(), "a+").or_panic();
    std2::vector<unsigned char> five{};
    mut five.resize(5, 0);
    CHECK_EQ(mut f.read(mut five.slice()).or_panic(), 5u);
    CHECK_EQ(five[0], static_cast<unsigned char>('h'));
    CHECK_EQ(mut f.write_text("!").or_panic(), 1u);
    CHECK(mut f.flush());
  }
  CHECK(get(path.str()) == std2::string_view("hello world!"));
}

// read_line, with standard input redirected to a file the test wrote.
void read_line(const std2::string^ dir) safe {
  std2::string path = in(dir, "stdin");
  {
    file f = file::open(path.str(), "wb").or_panic();
    std2::vector<unsigned char> data = bytes_of("first\r\nsecond é\n\nbad ");
    mut data.push_back(0xff);
    mut data.push_back('\n');
    std2::vector<unsigned char> tail = bytes_of("only cr\r\rlast");
    mut data.append_range(tail.slice());
    mut f.write(data.slice()).or_panic();
  }
  unsafe {
    std::string c_path(path.data(), path.size());
    CHECK(std::freopen(c_path.c_str(), "rb", stdin) != nullptr);
  }
  auto line = std2::read_line().or_panic();
  CHECK((rel line).or_panic() == std2::string_view("first"));
  line = std2::read_line().or_panic();
  CHECK((rel line).or_panic() == std2::string_view("second é"));
  line = std2::read_line().or_panic();
  CHECK((rel line).or_panic().empty());                 // an empty line is a line
  CHECK_EQ(std2::read_line().err_or_panic(), EILSEQ);   // and reading goes on after it
  line = std2::read_line().or_panic();
  // Only a carriage return at the very end of a line is its ending; the last
  // line needs no ending.
  CHECK((rel line).or_panic() == std2::string_view("only cr\r\rlast"));
  CHECK(std2::read_line().or_panic().is_none());
  CHECK(std2::read_line().or_panic().is_none());
  // Standard input that can't be read (a directory) is an error, not the
  // end of input.
  unsafe {
    std::string c_dir(dir.data(), dir.size());
    CHECK(std::freopen(c_dir.c_str(), "r", stdin) != nullptr);
  }
  CHECK_EQ(std2::read_line().err_or_panic(), EISDIR);
}

int main(int argc, char** argv) safe {
  unsafe { std2::string dir = directory(argc, argv); }
  open_errors(dir);
  every_mode(dir);
  write_and_read(dir);
  closes_on_drop(dir);
  flush(dir);
  truncate_and_append(dir);
  read_to_end(dir);
  read_to_string(dir);
  wrong_direction(dir);
  switching_direction(dir);
  read_line(dir);
  return 0;
}
