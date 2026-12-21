// std2 additions: expected's queries and combinators, the remaining atomic
// operations, fill and copy on slices, print / eprint / eprintln, and weak
// references for rc and arc.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t 2>%t.err | FileCheck %s
// RUN: FileCheck %s --check-prefix=ERR < %t.err
// RUN: not --crash %t copy 2>&1 | FileCheck %s --check-prefix=LEN
// RUN: not --crash %t err 2>&1 | FileCheck %s --check-prefix=EXPECT

#feature on safety
#include <std2.h>

using result = std2::expected<int, std2::string>;

result half(int x) safe {
  if (x % 2 != 0) return .err(std2::string("odd"));
  return .ok(x / 2);
}

struct Noisy {
  int id;
  explicit Noisy(int i) safe : id(i) { }
  ~Noisy() safe { unsafe { printf("drop %d\n", id); } }
};

int main(int argc, char** argv) safe {
  unsafe { char mode = argc > 1 ? argv[1][0] : ' '; }

  // expected
  unsafe { printf("is %d %d %d %d\n", half(4).is_ok(), half(4).is_err(), half(3).is_ok(), half(3).is_err()); }
  // CHECK: is 1 0 0 1
  unsafe { printf("values %d %d %d\n", half(8).unwrap_or(-1), half(7).unwrap_or(-1), half(8).expect("even")); }
  // CHECK: values 4 -1 4
  std2::string why = half(7).err_or_panic();
  unsafe { printf("unwrap_err %.*s\n", (int)why.size(), why.data()); }
  // CHECK: unwrap_err odd
  auto doubled = half(8).map([](int v) safe { return v * 10L; });
  auto kept = half(7).map([](int v) safe { return v * 10L; });
  unsafe { printf("map %ld %d\n", (rel doubled).unwrap_or(0L), kept.is_err()); }
  // CHECK: map 40 1
  auto sized = half(7).map_err([](std2::string e) safe { return e.size(); });
  unsafe { printf("map_err %zu\n", (rel sized).err_or_panic()); }
  // CHECK: map_err 3
  auto twice = half(8).and_then([](int v) safe { return half(v); });
  auto stuck = half(6).and_then([](int v) safe { return half(v); });
  auto never = half(5).and_then([](int v) safe { return half(v); });
  unsafe { printf("and_then %d %d %d\n", (rel twice).unwrap_or(-1), stuck.is_err(), never.is_err()); }
  // CHECK: and_then 2 1 1
  if (mode == 'e') {
    // EXPECT: must be even
    unsafe { printf("%d\n", half(5).expect("must be even")); }
  }

  // atomic
  std2::atomic<int> a(5);
  int before_add = a.fetch_add(2);
  int after_add = a.add_fetch(3);
  int before_sub = a.fetch_sub(1);
  int after_sub = a.sub_fetch(1);
  unsafe { printf("atomic add %d %d %d %d %d\n", before_add, after_add, before_sub, after_sub, a.load()); }
  // CHECK: atomic add 5 10 10 8 8
  int post = a++;
  int pre = ++a;
  unsafe { printf("atomic inc %d %d\n", post, pre); }
  // CHECK: atomic inc 8 10
  a.store(6);
  int old = a.exchange(12);
  unsafe { printf("exchange %d %d\n", old, a.load()); }
  // CHECK: exchange 6 12
  int expected = 11;
  bool swapped = a.compare_exchange_strong(^expected, 20);
  unsafe { printf("cas miss %d %d %d\n", swapped, expected, a.load()); }
  // CHECK: cas miss 0 12 12
  swapped = a.compare_exchange_strong(^expected, 20);
  unsafe { printf("cas hit %d %d %d\n", swapped, expected, a.load()); }
  // CHECK: cas hit 1 12 20
  while (!a.compare_exchange_weak(^expected, 21)) { }
  int and_old = a.fetch_and(0x14);
  int or_old = a.fetch_or(0x3);
  int xor_old = a.fetch_xor(0xff);
  unsafe { printf("bits %d %d %d %d %d\n", expected, and_old, or_old, xor_old, a.load()); }
  // CHECK: bits 20 21 20 23 232

  // fill and copy
  std2::vector<int> v{};
  mut v.resize(4, 0);
  int nine = 9;
  std2::fill(mut v.slice(), nine);
  std2::vector<int> w{};
  mut w.resize(4, 1);
  std2::copy(v.slice(), mut w.slice());
  *mut v.front() = 0;
  unsafe { printf("fill copy %d %d %d %d %d\n", v[0], v[3], w[0], w[3], (int)w.size()); }
  // CHECK: fill copy 0 9 9 9 4
  std2::vector<std2::string> names{};
  mut names.resize(2, std2::string("x"));
  std2::vector<std2::string> other{};
  mut other.resize(2, std2::string("long name"));
  std2::copy(other.slice(), mut names.slice());
  std2::string z("zz");
  std2::fill(mut other.slice(), z);
  unsafe { printf("strings %.*s %.*s\n", (int)names[1].size(), names[1].data(), (int)other[0].size(), other[0].data()); }
  // CHECK: strings long name zz
  if (mode == 'c') {
    // LEN: copy between slices of different lengths
    mut w.push_back(1);
    std2::copy(v.slice(), mut w.slice());
  }

  // print
  std2::print("a");
  std2::print(std2::string_view("b"));
  std2::print(12);
  std2::print(-3L);
  std2::print(1.5);
  std2::println("");
  // CHECK: ab12-31.500000
  std2::eprint("warn ");
  std2::eprint(7u);
  std2::eprint(0.25f);
  std2::eprintln("");
  std2::eprintln(42);
  std2::eprintln(2.0);
  std2::eprintln(std2::string_view("done"));
  // ERR: warn 70.250000
  // ERR-NEXT: 42
  // ERR-NEXT: 2.000000
  // ERR-NEXT: done

  // rc and its weak references
  {
    std2::rc<Noisy> r(Noisy(1));
    std2::rc<Noisy>::weak weak = r.downgrade();
    unsafe { printf("rc counts %zu %zu\n", r.strong_count(), r.weak_count()); }
    // CHECK: rc counts 1 1
    bool unique = match(mut r.get_mut()) { .some(_) => true; .none => false; };
    {
      std2::optional<std2::rc<Noisy>> up = weak.upgrade();
      std2::rc<Noisy> second = (rel up).or_panic();
      unsafe { printf("rc upgraded %d %zu %d\n", second->id, r.strong_count(), unique); }
      // CHECK: rc upgraded 1 2 0
      bool shared = match(mut r.get_mut()) { .some(_) => true; .none => false; };
      unsafe { printf("rc shared %d\n", shared); }
      // CHECK: rc shared 0
    }
    std2::rc<Noisy>::weak weak2 = cpy weak;
    drp r;
    // CHECK: drop 1
    unsafe { printf("rc gone %d %d\n", weak.upgrade().is_none(), weak2.upgrade().is_none()); }
    // CHECK: rc gone 1 1
  }
  {
    std2::rc<int> only(3);
    match(mut only.get_mut()) { .some(p) => void(*p = 4); .none => void(); };
    unsafe { printf("rc get_mut %d\n", *only); }
    // CHECK: rc get_mut 4
  }

  // arc and its weak references
  {
    std2::arc<Noisy> r(Noisy(2));
    std2::arc<Noisy>::weak weak = r.downgrade();
    std2::arc<Noisy> second = weak.upgrade().or_panic();
    unsafe { printf("arc %d %d %zu %zu\n", (*r).id, second->id, r.strong_count(), r.weak_count()); }
    // CHECK: arc 2 2 2 1
    drp second;
    drp r;
    // CHECK: drop 2
    unsafe { printf("arc gone %d\n", weak.upgrade().is_none()); }
    // CHECK: arc gone 1
  }
  unsafe { printf("end\n"); }
  // CHECK: end
  // CHECK-NOT: drop
  return 0;
}
