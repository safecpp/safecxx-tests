// The examples of spec/std2-guide/filesystem.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2/filesystem.h>
#include <std2/format.h>
#include <cassert>
#include <cerrno>
#include <filesystem>
#include <string>

using namespace std2;
namespace fs = std2::filesystem;

// example: join
void path_join() safe {
  assert(fs::join("notes", "a.txt") == "notes/a.txt");
  assert(fs::join("notes/", "a.txt") == "notes/a.txt");
  assert(fs::join("notes", "/etc/hosts") == "/etc/hosts");
}

// example: file_name
void path_file_name() safe {
  assert(fs::file_name("notes/a.txt") == "a.txt");
  assert(fs::file_name("notes/").empty());
}

// example: parent_path
void path_parent() safe {
  assert(fs::parent_path("notes/a.txt") == "notes");
  assert(fs::parent_path("a.txt").empty());
}

// example: extension
void path_extension() safe {
  assert(fs::extension("notes/a.tar.gz") == ".gz");
  assert(fs::extension("notes/README").empty());
  assert(fs::extension(".profile").empty());
}

// example: stem
void path_stem() safe {
  assert(fs::stem("notes/a.txt") == "a");
  assert(fs::stem("a.tar.gz") == "a.tar");
}

// example: is_absolute
void path_is_absolute() safe {
  assert(fs::is_absolute("/tmp"));
  assert(!fs::is_absolute("notes/a.txt"));
}

// example: normalized
void path_normalized() safe {
  assert(fs::normalized("a/./b/../c") == "a/c");
}

// example: exists setup
// Makes a directory of its own, and removes it at the end.
struct scratch {
  string path;

  scratch() safe : path(make()) { }
  ~scratch() safe { fs::remove_all(path.str()).or_panic(); }

  string file(const self^, string_view name) safe {
    return fs::join(self->path.str(), name);
  }

  static string make() safe {
    string base = fs::join(fs::temp_directory_path().or_panic().str(), "std2-guide-fs");
    for (int i = 0;; ++i) {
      string path = format("{}-{}", base, i);
      if (fs::create_directory(path.str()).or_panic())  // false if it exists
        return rel path;
    }
  }
};

// example: exists
void file_exists() safe {
  scratch dir;
  string path = dir.file("a.txt");
  assert(!fs::exists(path.str()));
  fs::write(path.str(), "text").or_panic();
  assert(fs::exists(path.str()));
}

// example: is_file
void file_is_file() safe {
  scratch dir;
  string path = dir.file("a.txt");
  fs::write(path.str(), "text").or_panic();
  assert(fs::is_file(path.str()));
  assert(!fs::is_file(dir.path.str()));
}

// example: is_directory
void file_is_directory() safe {
  scratch dir;
  assert(fs::is_directory(dir.path.str()));
  assert(!fs::is_directory(dir.file("missing").str()));
}

// example: is_symlink
void file_is_symlink() safe {
  scratch dir;
  string path = dir.file("link");
  // std2 has no function that makes a link.
  unsafe {
    std::filesystem::create_symlink("target", std::string(path.data(), path.size()));
  }
  assert(fs::is_symlink(path.str()));
  assert(!fs::exists(path.str()));  // what it points to doesn't exist
}

// example: file_size
void file_file_size() safe {
  scratch dir;
  string path = dir.file("a.txt");
  fs::write(path.str(), "hello").or_panic();
  assert(fs::file_size(path.str()).or_panic() == 5);
  assert(fs::file_size(dir.file("b.txt").str()).err_or_panic() == ENOENT);
}

// example: last_write_time
void file_last_write_time() safe {
  scratch dir;
  string path = dir.file("a.txt");
  fs::write(path.str(), "text").or_panic();
  auto written = fs::last_write_time(path.str()).or_panic();
  assert(written > chrono::parse_utc("2020-01-01T00:00:00Z").or_panic());
}

// example: create_directory
void make_directory() safe {
  scratch dir;
  string notes = dir.file("notes");
  assert(fs::create_directory(notes.str()).or_panic());
  assert(!fs::create_directory(notes.str()).or_panic());  // it exists
  assert(fs::create_directory(dir.file("x/y").str()).err_or_panic() == ENOENT);
}

// example: create_directories
void make_directories() safe {
  scratch dir;
  string deep = dir.file("one/two/three");
  assert(fs::create_directories(deep.str()).or_panic());
  assert(fs::is_directory(deep.str()));
}

// example: copy_file
void file_copy() safe {
  scratch dir;
  string a = dir.file("a.txt");
  string b = dir.file("b.txt");
  fs::write(a.str(), "text").or_panic();
  fs::copy_file(a.str(), b.str()).or_panic();
  assert(fs::read_to_string(b.str()).or_panic() == "text");
  assert(fs::copy_file(a.str(), b.str()).err_or_panic() == EEXIST);
  assert(fs::copy_file(a.str(), b.str(), true).is_ok());
}

// example: rename
void file_rename() safe {
  scratch dir;
  string a = dir.file("a.txt");
  string b = dir.file("b.txt");
  fs::write(a.str(), "text").or_panic();
  fs::rename(a.str(), b.str()).or_panic();
  assert(!fs::exists(a.str()));
  assert(fs::exists(b.str()));
}

// example: remove
void file_remove() safe {
  scratch dir;
  string path = dir.file("a.txt");
  fs::write(path.str(), "text").or_panic();
  assert(fs::remove(path.str()).or_panic());
  assert(!fs::remove(path.str()).or_panic());  // nothing is left to remove
}

// example: remove_all
void file_remove_all() safe {
  scratch dir;
  string notes = dir.file("notes");
  fs::create_directory(notes.str()).or_panic();
  fs::write(fs::join(notes.str(), "a.txt").str(), "text").or_panic();
  assert(fs::remove(notes.str()).err_or_panic() == ENOTEMPTY);
  assert(fs::remove_all(notes.str()).or_panic() == 2);  // the file and the directory
}

// example: read
void whole_file_read() safe {
  scratch dir;
  string path = dir.file("data");
  fs::write(path.str(), "ab").or_panic();
  vector<unsigned char> bytes = fs::read(path.str()).or_panic();
  assert((bytes == vector<unsigned char>{'a', 'b'}));
}

// example: read_to_string
void whole_file_read_to_string() safe {
  scratch dir;
  string path = dir.file("a.txt");
  fs::write(path.str(), "text").or_panic();
  assert(fs::read_to_string(path.str()).or_panic() == "text");
  assert(fs::read_to_string(dir.file("b.txt").str()).err_or_panic() == ENOENT);
}

// example: write
void whole_file_write() safe {
  scratch dir;
  string path = dir.file("a.txt");
  fs::write(path.str(), "old").or_panic();
  fs::write(path.str(), "new").or_panic();  // replaces the contents
  assert(fs::read_to_string(path.str()).or_panic() == "new");
  vector<unsigned char> bytes = {1, 2, 3};
  fs::write(path.str(), bytes.slice()).or_panic();
  assert(fs::file_size(path.str()).or_panic() == 3);
}

// example: read_directory
void list_directory() safe {
  scratch dir;
  fs::write(dir.file("a.txt").str(), "text").or_panic();
  fs::create_directory(dir.file("sub").str()).or_panic();
  int files = 0;
  int directories = 0;
  for (fs::directory_entry e : fs::read_directory(dir.path.str()).or_panic()) {
    if (e.type == fs::file_type::regular) ++files;
    if (e.type == fs::file_type::directory) ++directories;
  }
  assert(files == 1 && directories == 1);
}

// example: read_directory_recursive
void list_directory_recursive() safe {
  scratch dir;
  fs::create_directory(dir.file("sub").str()).or_panic();
  fs::write(dir.file("sub/a.txt").str(), "text").or_panic();
  auto all = fs::read_directory_recursive(dir.path.str()).or_panic();
  assert(all.size() == 2);
  assert(all[0].name() == "sub");
  assert(all[1].name() == "a.txt");
}

// example: directory_entry
void directory_entry_members() safe {
  scratch dir;
  string path = dir.file("a.txt");
  fs::write(path.str(), "text").or_panic();
  auto all = fs::read_directory(dir.path.str()).or_panic();
  assert(all[0].path == path);
  assert(all[0].type == fs::file_type::regular);
  assert(all[0].is_utf8);
}

// example: directory_entry::name
void directory_entry_name() safe {
  scratch dir;
  fs::write(dir.file("a.txt").str(), "text").or_panic();
  auto all = fs::read_directory(dir.path.str()).or_panic();
  assert(all[0].name() == "a.txt");
}

// example: file_type
void file_type_values() safe {
  scratch dir;
  fs::create_directory(dir.file("sub").str()).or_panic();
  auto all = fs::read_directory(dir.path.str()).or_panic();
  assert(all[0].type == fs::file_type::directory);
}

// example: current_path
void known_current_path() safe {
  string here = fs::current_path().or_panic();
  assert(fs::is_absolute(here.str()) && fs::is_directory(here.str()));
}

// example: temp_directory_path
void known_temp_directory() safe {
  string temp = fs::temp_directory_path().or_panic();
  assert(fs::is_directory(temp.str()));
}

// example: absolute
void known_absolute() safe {
  string here = fs::current_path().or_panic();
  string path = fs::absolute("a.txt").or_panic();
  assert(path == fs::join(here.str(), "a.txt"));
}

// example: canonical
void known_canonical() safe {
  scratch dir;
  fs::create_directory(dir.file("sub").str()).or_panic();
  string direct = fs::canonical(dir.path.str()).or_panic();
  string around = fs::canonical(dir.file("sub/..").str()).or_panic();
  assert(direct == around);
  assert(fs::canonical(dir.file("missing").str()).err_or_panic() == ENOENT);
}
// end

int main() {
  path_join(); path_file_name(); path_parent(); path_extension(); path_stem();
  path_is_absolute(); path_normalized(); file_exists(); file_is_file();
  file_is_directory(); file_is_symlink(); file_file_size();
  file_last_write_time(); make_directory(); make_directories(); file_copy();
  file_rename(); file_remove(); file_remove_all(); whole_file_read();
  whole_file_read_to_string(); whole_file_write(); list_directory();
  list_directory_recursive(); directory_entry_members(); directory_entry_name();
  file_type_values(); known_current_path(); known_temp_directory();
  known_absolute(); known_canonical();
}
