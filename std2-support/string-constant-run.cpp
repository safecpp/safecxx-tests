// Runs std2::string_constant<C> values made from string literals: the text
// is the literal without its terminating null, a global one is a constant,
// and the borrow (to static storage) may outlive the function that made it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

namespace std2 {
template<class CharT>
class string_constant {
  const [CharT; dyn]^/static _text;
  string_constant() = delete;

public:
  const [CharT; dyn]^/static text(self) noexcept safe { return self._text; }
};
} // namespace std2

extern "C" void abort();
static void check(bool OK) safe {
  if (!OK)
    unsafe { abort(); }
}

// CHECK: @_ZL6global = {{.*}}constant %"class.std2::string_constant" { { ptr, i64 } { ptr @.str{{[.0-9]*}}, i64 6 } }
// CHECK-NOT: __cxx_global_var_init
const std2::string_constant<char> global = "global";

static unsigned long length(std2::string_constant<char> sc) safe {
  return (*sc.text())~length;
}

static const [char; dyn]^/static keep() safe {
  std2::string_constant<char> local = "kept";
  return local.text();
}

struct Holder {
  std2::string_constant<char> sc;
};

int main() safe {
  check(length("hello") == 5);
  check(length("") == 0);
  check(length("a" "bc") == 3);
  check(length("a\0b") == 3);

  std2::string_constant<char> s = "xyz";
  const [char; dyn]^/static t = s.text();
  check((*t)[0] == 'x');
  check((*t)[2] == 'z');

  check((*global.text())~length == 6);
  check((*global.text())[5] == 'l');

  check((*keep())~length == 4);
  check((*keep())[3] == 't');

  std2::string_constant<char8_t> u = u8"é";
  check((*u.text())~length == 2);

  Holder h { "held" };
  check((*h.sc.text())~length == 4);

  // Accepted through the move constructor (Circle: ambiguous).
  std2::string_constant<char> braced { "braced" };
  check((*braced.text())~length == 6);
  return 0;
}
