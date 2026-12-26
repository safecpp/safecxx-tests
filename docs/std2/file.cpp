// The examples of spec/std2-guide/file.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: printf 'Ada\nGrace\n' | %t > %t.out 2> %t.err
// RUN: FileCheck %s --check-prefix=OUT --match-full-lines < %t.out
// RUN: FileCheck %s --check-prefix=ERR --match-full-lines < %t.err
// OUT: Loading... done
// OUT-NEXT: 3
// OUT-NEXT: true
// OUT-NEXT: Total:
// OUT-NEXT: 1.500000
// ERR: warning: 2 files skipped
// ERR-NEXT: cannot open the file

#feature on safety
#include <std2/filesystem.h>
#include <std2/format.h>
#include <cassert>
#include <cerrno>

using namespace std2;
namespace fs = std2::filesystem;

// example: file::open setup
// Makes a directory of its own, and removes it at the end.
struct scratch {
  string path;

  scratch() safe : path(make()) { }
  ~scratch() safe { fs::remove_all(path.str()).or_panic(); }

  string file(const self^, string_view name) safe {
    return fs::join(self->path.str(), name);
  }

  static string make() safe {
    string base = fs::join(fs::temp_directory_path().or_panic().str(), "std2-guide-file");
    for (int i = 0;; ++i) {
      string path = format("{}-{}", base, i);
      if (fs::create_directory(path.str()).or_panic())  // false if it exists
        return rel path;
    }
  }
};

// example: file::open
void file_open() safe {
  scratch dir;
  string path = dir.file("notes.txt");
  assert(file::open(path.str(), "r").err_or_panic() == ENOENT);
  {
    file f = file::open(path.str(), "w").or_panic();
    mut f.write_text("one").or_panic();
  }
  file f = file::open(path.str(), "r").or_panic();
  assert(mut f.read_to_string().or_panic() == "one");
}

// example: ~file
void file_close() safe {
  scratch dir;
  string path = dir.file("notes.txt");
  {
    file f = file::open(path.str(), "w").or_panic();
    mut f.write_text("text").or_panic();
  }  // 'f' is dropped here, which writes the text out and closes the file
  assert(fs::read_to_string(path.str()).or_panic() == "text");
}

// example: file::read
void file_read() safe {
  scratch dir;
  string path = dir.file("data");
  fs::write(path.str(), "hello").or_panic();

  file f = file::open(path.str(), "r").or_panic();
  vector<unsigned char> buffer;
  mut buffer.resize(4, 0);
  assert(mut f.read(mut buffer.slice()).or_panic() == 4);
  assert(buffer[0] == 'h');
  assert(mut f.read(mut buffer.slice()).or_panic() == 1);  // the end is near
  assert(mut f.read(mut buffer.slice()).or_panic() == 0);  // the end
}

// example: file::read_to_end
void file_read_to_end() safe {
  scratch dir;
  string path = dir.file("data");
  fs::write(path.str(), "abc").or_panic();

  file f = file::open(path.str(), "r").or_panic();
  vector<unsigned char> bytes = mut f.read_to_end().or_panic();
  assert((bytes == vector<unsigned char>{'a', 'b', 'c'}));
}

// example: file::read_to_string
void file_read_to_string() safe {
  scratch dir;
  string path = dir.file("names.txt");
  fs::write(path.str(), "Ada\nGrace\n").or_panic();

  file f = file::open(path.str(), "r").or_panic();
  string text = mut f.read_to_string().or_panic();
  assert(text == "Ada\nGrace\n");
}

// example: file::write
void file_write() safe {
  scratch dir;
  string path = dir.file("data");
  {
    file f = file::open(path.str(), "w").or_panic();
    vector<unsigned char> bytes = {0, 255, 7};
    assert(mut f.write(bytes.slice()).or_panic() == 3);
  }
  assert(fs::file_size(path.str()).or_panic() == 3);
}

// example: file::write_text
void file_write_text() safe {
  scratch dir;
  string path = dir.file("log.txt");
  {
    file f = file::open(path.str(), "a").or_panic();
    assert(mut f.write_text("start\n").or_panic() == 6);
    mut f.write_text(format("{} items\n", 3).str()).or_panic();
  }
  assert(fs::read_to_string(path.str()).or_panic() == "start\n3 items\n");
}

// example: file::flush
void file_flush() safe {
  scratch dir;
  string path = dir.file("log.txt");
  file f = file::open(path.str(), "w").or_panic();
  mut f.write_text("saved").or_panic();
  assert(mut f.flush());
  assert(fs::read_to_string(path.str()).or_panic() == "saved");
}

// example: file::seek
void file_seek() safe {
  scratch dir;
  string path = dir.file("data");
  file f = file::open(path.str(), "w+").or_panic();
  mut f.write_text("hello world").or_panic();
  assert(mut f.seek(6).or_panic() == 6);
  assert(mut f.read_to_string().or_panic() == "world");
}

// example: seek_from
void file_seek_from() safe {
  scratch dir;
  string path = dir.file("data");
  file f = file::open(path.str(), "w+").or_panic();
  mut f.write_text("hello world").or_panic();
  assert(mut f.seek(-5, seek_from::end).or_panic() == 6);
  assert(mut f.seek(-2, seek_from::current).or_panic() == 4);
  assert(mut f.seek(0, seek_from::start).or_panic() == 0);
}

// example: file::position
void file_position() safe {
  scratch dir;
  string path = dir.file("data");
  file f = file::open(path.str(), "w").or_panic();
  assert(mut f.position().or_panic() == 0);
  mut f.write_text("hello").or_panic();
  assert(mut f.position().or_panic() == 5);
}

// example: io_error
void io_error_construct() safe {
  int code = file::open("/no/such/file", "r").err_or_panic();
  io_error e(code);
  assert(e.code == ENOENT);
  assert(format("{}", e) == "No such file or directory");
}

// example: io_error::operator==
void io_error_equal() safe {
  assert(io_error(ENOENT) == io_error(ENOENT));
  assert(io_error(ENOENT) != io_error(EACCES));
}

// example: print
void print_example() safe {
  print("Loading...");
  print(" done\n");
}

// example: println
void println_example() safe {
  println(3);
  println(1 < 2);
  println("Total:");
  println(1.5);  // writes 1.500000
}

// example: eprint
void eprint_example() safe {
  eprint("warning: ");
  eprint(2);
  eprint(" files skipped\n");
}

// example: eprintln
void eprintln_example() safe {
  eprintln("cannot open the file");
}

// example: read_line
void read_line_example() safe {
  // Standard input holds two lines, "Ada" and "Grace".
  vector<string> names;
  while (true) {
    optional<string> line = read_line().or_panic();
    if (line.is_none()) break;
    mut names.push_back((rel line).or_panic());
  }
  assert(names.size() == 2);
  assert(names[0] == "Ada" && names[1] == "Grace");
}
// end

int main() {
  file_open(); file_close(); file_read(); file_read_to_end();
  file_read_to_string(); file_write(); file_write_text(); file_flush();
  file_seek(); file_seek_from(); file_position(); io_error_construct();
  io_error_equal(); print_example(); println_example(); eprint_example();
  eprintln_example(); read_line_example();
}
