// std2::filesystem: paths as text, questions about files, making, copying,
// renaming and removing them, listing directories, reading and writing whole
// files; and the error values, with io_error's description of them.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: rm -rf %t.dir && mkdir -p %t.dir
// RUN: %t %t.dir

#include <cerrno>
#include <cstdlib>
#include <cstring>

#include "Inputs/check.h"
#include <std2/filesystem.h>

#feature on safety

namespace fs = std2::filesystem;
using std2::string;
using std2::string_view;
using std2::vector;

std2::string directory(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : std::getenv("TMPDIR");
  if (!dir) dir = "/tmp";
  return fs::join(string(std2::slice_from_raw_parts(dir, std::strlen(dir))).str(), "std2-unit-filesystem");
}

void paths() safe {
  CHECK(fs::join("a", "b").str() == "a/b");
  CHECK(fs::join("a/", "b").str() == "a/b");
  CHECK(fs::join("", "b").str() == "b");
  CHECK(fs::join("a", "/b").str() == "/b");
  CHECK(fs::join("é", "€.txt").str() == "é/€.txt");
  CHECK(fs::file_name("a/b.txt") == "b.txt");
  CHECK(fs::file_name("a/").empty());
  CHECK(fs::file_name("/").empty());
  CHECK(fs::file_name("").empty());
  CHECK(fs::file_name("ä/ö.ü") == "ö.ü");
  CHECK(fs::parent_path("a/b.txt") == "a");
  CHECK(fs::parent_path("/a") == "/");
  CHECK(fs::parent_path("/") == "/");
  CHECK(fs::parent_path("a").empty());
  CHECK(fs::parent_path("ä//ö") == "ä");
  CHECK(fs::extension("a.b/c.tar.gz") == ".gz");
  CHECK(fs::extension("a.b/c").empty());
  CHECK(fs::extension(".profile").empty());
  CHECK(fs::extension("a.") == ".");
  CHECK(fs::stem("a.b/c.tar.gz") == "c.tar");
  CHECK(fs::stem(".profile") == ".profile");
  CHECK(fs::stem("..") == "..");
  CHECK(fs::stem("").empty());
  CHECK(fs::is_absolute("/a"));
  CHECK(!fs::is_absolute("a"));
  CHECK(fs::normalized("a/./b/../c").str() == "a/c");
  CHECK(fs::normalized("").str() == "");
}

void files(const string^ dir) safe {
  string a = fs::join(dir->str(), "a.txt");
  string b = fs::join(dir->str(), "b.txt");
  CHECK(!fs::exists(a.str()));
  CHECK_EQ(fs::file_size(a.str()).err_or_panic(), ENOENT);
  CHECK_EQ(fs::read_to_string(a.str()).err_or_panic(), ENOENT);
  auto before = std2::chrono::system_clock::now() - std2::chrono::seconds(10);
  fs::write(a.str(), "héllo").or_panic();
  auto written = fs::last_write_time(a.str()).or_panic();
  CHECK(written > before);
  CHECK(written < std2::chrono::system_clock::now() + std2::chrono::seconds(10));
  CHECK(fs::exists(a.str()));
  CHECK(fs::is_file(a.str()));
  CHECK(!fs::is_directory(a.str()));
  CHECK(!fs::is_symlink(a.str()));
  CHECK_EQ(fs::file_size(a.str()).or_panic(), 6u);
  CHECK(fs::read_to_string(a.str()).or_panic().str() == "héllo");
  CHECK_EQ(fs::read(a.str()).or_panic().size(), 6u);

  fs::copy_file(a.str(), b.str()).or_panic();
  CHECK_EQ(fs::copy_file(a.str(), b.str()).err_or_panic(), EEXIST);
  vector<unsigned char> bytes{};
  mut bytes.push_back(0xff);
  fs::write(a.str(), bytes.slice()).or_panic();
  CHECK_EQ(fs::read_to_string(a.str()).err_or_panic(), EILSEQ);
  CHECK_EQ(fs::read(a.str()).or_panic()[0], 0xffu);
  fs::copy_file(a.str(), b.str(), true).or_panic();
  CHECK_EQ(fs::file_size(b.str()).or_panic(), 1u);

  fs::write(a.str(), "new").or_panic();
  fs::rename(a.str(), b.str()).or_panic();
  CHECK(!fs::exists(a.str()));
  CHECK(fs::read_to_string(b.str()).or_panic().str() == "new");
  CHECK_EQ(fs::rename(a.str(), b.str()).err_or_panic(), ENOENT);

  CHECK(fs::remove(b.str()).or_panic());
  CHECK(!fs::remove(b.str()).or_panic());
}

void directories(const string^ dir) safe {
  string deep = fs::join(dir->str(), "one/two/three");
  CHECK_EQ(fs::create_directory(deep.str()).err_or_panic(), ENOENT);
  CHECK(fs::create_directories(deep.str()).or_panic());
  CHECK(!fs::create_directories(deep.str()).or_panic());
  CHECK(!fs::create_directory(deep.str()).or_panic());
  CHECK(fs::is_directory(deep.str()));
  fs::write(fs::join(deep.str(), "f").str(), "").or_panic();
  string one = fs::join(dir->str(), "one");
  CHECK_EQ(fs::remove(one.str()).err_or_panic(), ENOTEMPTY);

  vector<fs::directory_entry> top = fs::read_directory(one.str()).or_panic();
  CHECK_EQ(top.size(), 1u);
  CHECK(top[0].name() == "two");
  CHECK(top[0].type == fs::file_type::directory);
  CHECK(top[0].is_utf8);
  CHECK(top[0].path.str() == fs::join(one.str(), "two").str());
  vector<fs::directory_entry> all = fs::read_directory_recursive(one.str()).or_panic();
  CHECK_EQ(all.size(), 3u);
  CHECK(all[2].name() == "f");
  CHECK(all[2].type == fs::file_type::regular);

  CHECK(fs::read_directory(deep.str()).or_panic().size() == 1u);
  CHECK_EQ(fs::read_directory(fs::join(deep.str(), "none").str()).err_or_panic(), ENOENT);
  CHECK_EQ(fs::read_directory(fs::join(deep.str(), "f").str()).err_or_panic(), ENOTDIR);

  string round = fs::join(deep.str(), "../../two/./three");
  CHECK(fs::canonical(round.str()).or_panic().str() ==
        fs::canonical(deep.str()).or_panic().str());
  CHECK_EQ(fs::canonical(fs::join(deep.str(), "none").str()).err_or_panic(), ENOENT);
  CHECK_EQ(fs::remove_all(one.str()).or_panic(), 4u);
  CHECK_EQ(fs::remove_all(one.str()).or_panic(), 0u);
  CHECK(!fs::exists(one.str()));
}

// A path that the operating system would cut at a zero byte, or that is empty,
// never reaches it.
void rejected_paths(const string^ dir) safe {
  string zero = cpy *dir;
  mut zero.push(char32_t(0));
  mut zero += "x";
  CHECK(!fs::exists(zero.str()));
  CHECK(!fs::is_directory(zero.str()));
  CHECK(!fs::is_file(""));
  CHECK_EQ(fs::remove_all(zero.str()).err_or_panic(), EINVAL);
  CHECK_EQ(fs::remove("").err_or_panic(), EINVAL);
  CHECK_EQ(fs::rename(dir->str(), zero.str()).err_or_panic(), EINVAL);
  CHECK_EQ(fs::create_directories(zero.str()).err_or_panic(), EINVAL);
  CHECK_EQ(fs::read_directory(zero.str()).err_or_panic(), EINVAL);
  CHECK_EQ(fs::write(zero.str(), "x").err_or_panic(), EINVAL);
  CHECK_EQ(fs::absolute("").err_or_panic(), EINVAL);
}

// A file whose name isn't UTF-8 is listed with a replacement.
void name_not_utf8(const string^ dir) safe {
  unsafe {
    std::string name(dir->data(), dir->size());
    mut name += "/bad\xff";
    std::FILE* f = std::fopen(name.c_str(), "w");
    // Some file systems refuse such a name.
    if (!f) return;
    std::fclose(f);
  }
  vector<fs::directory_entry> all = fs::read_directory(dir->str()).or_panic();
  CHECK_EQ(all.size(), 1u);
  CHECK(!all[0].is_utf8);
  CHECK(all[0].name() == "bad\uFFFD");
}

void known_paths() safe {
  string here = fs::current_path().or_panic();
  CHECK(fs::is_absolute(here.str()));
  CHECK(fs::absolute("x").or_panic().str() == fs::join(here.str(), "x").str());
  CHECK(fs::temp_directory_path().is_ok());
}

void error_text() safe {
  std2::io_error e(ENOENT);
  CHECK(e.std2::error::message().str() == "No such file or directory");
  CHECK(std2::format("{}", e).str() == "No such file or directory");
  CHECK(e == std2::io_error(ENOENT));
  CHECK(!std2::io_error(123456).std2::error::message().empty());
}

int main(int argc, char** argv) {
  string dir = directory(argc, argv);
  fs::remove_all(dir.str()).or_panic();
  fs::create_directory(dir.str()).or_panic();
  paths();
  files(dir);
  directories(dir);
  rejected_paths(dir);
  name_not_utf8(dir);
  known_paths();
  error_text();
  fs::remove_all(dir.str()).or_panic();
}
