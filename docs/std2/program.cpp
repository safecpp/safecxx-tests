// The examples of spec/std2-guide/program.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>
#include <cstring>

using namespace std2;

// example: panic setup
int percent(int part, int whole) safe {
  if (whole == 0) panic("percent of nothing");
  return 100 * part / whole;
}

// example: panic
void call_panic() safe {
  assert(percent(1, 4) == 25);
  // percent(1, 0) would end the program here
}

// example: panic_bounds setup
struct week {
  [int; 7] hours;

  int on_day(const self^, int day) safe {
    if (day < 1 || day > 7) panic_bounds("day must be from 1 to 7");
    return self->hours[day - 1];
  }
};

// example: panic_bounds
void call_panic_bounds() safe {
  week w{{8, 8, 8, 8, 4, 0, 0}};
  assert(w.on_day(5) == 4);
}

// example: panic_code
void panic_codes() safe {
  assert(panic_code::generic != panic_code::bounds);
}

// example: source_location::current setup
uint32_t line_of_caller(source_location loc = source_location::current()) safe {
  return loc.line();
}

// example: source_location::current
void current() safe {
  uint32_t first = line_of_caller();
  uint32_t second = line_of_caller();
  assert(second == first + 1);

  source_location made = source_location::current("table.txt", "row", 3, 1);
  assert(made.line() == 3);
}

// example: file_name
void file_name() safe {
  source_location loc = source_location::current("table.txt", "row", 3, 1);
  const char* name = loc.file_name();
  unsafe { assert(std::strcmp(name, "table.txt") == 0); }
}

// example: function_name
void function_name() safe {
  source_location loc = source_location::current();
  const char* name = loc.function_name();
  unsafe { assert(std::strcmp(name, "function_name") == 0); }
}

// example: line
void line() safe {
  source_location loc = source_location::current("table.txt", "row", 3, 1);
  assert(loc.line() == 3);
}

// example: column
void column() safe {
  source_location loc = source_location::current("table.txt", "row", 3, 1);
  assert(loc.column() == 1);
}

// example: args
void read_args() safe {
  vector<string_view/static> arguments = args();
  assert(arguments.size() == 1);  // only the program's name
}

// example: env_var
void read_env_var() safe {
  assert(env_var("PATH").is_ok());
  assert(env_var("NO_SUCH_VARIABLE").is_err());
}

// example: env_error
void read_env_error() safe {
  env_error e = env_var("NO_SUCH_VARIABLE").err_or_panic();
  assert(e == env_error::not_present);
  assert(e.error::message() == "environment variable not found");
}

// example: exit
void leave() safe {
  string text("not destroyed");
  assert(!text.empty());
  std2::exit(0);  // the program ends here, with status 0
}
// end

int main() {
  call_panic(); call_panic_bounds(); panic_codes(); current(); file_name();
  function_name(); line(); column(); read_args(); read_env_var();
  read_env_error(); leave();
  return 1;  // 'leave' doesn't return
}
