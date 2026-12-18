// As in Circle 226, in a safety file a range-based for over an integer N
// counts from zero up to N; the counter has N's type (unqualified).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

template<class T, class U> struct same { static constexpr bool value = false; };
template<class T> struct same<T, T> { static constexpr bool value = true; };

int sum_to(int n) safe {
  int sum = 0;
  for (int i : n)
    sum += i;
  return sum;
}

template<auto N>
long sum_template() safe {
  long sum = 0;
  for (auto i : N) {
    static_assert(same<decltype(i), decltype(N)>::value);
    sum += i;
  }
  return sum;
}

int main() safe {
  if (sum_to(10) != 45)
    return 1;
  if (sum_to(0) != 0)
    return 2;

  unsigned count = 0;
  for (unsigned k : 5u)
    count += 1;
  if (count != 5)
    return 3;

  const short s = 4;
  int last = -1;
  for (auto a : s) {
    static_assert(same<decltype(a), short>::value);
    last = a;
  }
  if (last != 3)
    return 4;

  if (sum_template<4L>() != 6)
    return 5;

  int nested = 0;
  for (int i : 3)
    for (int j : i)
      nested += 1;
  if (nested != 3)
    return 6;
  return 0;
}
