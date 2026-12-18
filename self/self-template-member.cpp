// 'self.member' in a member template of a class template: the borrow 'self'
// has a dependent type, and is read like a dependent pointer before the
// member of the current instantiation is accessed through it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

template<typename T+>
struct Vec {
  int n;

  Vec() safe;
  void push_back(self^, T obj) safe;
  int count(const self^) safe { return self.n; }

  template<typename... Ts>
  void emplace_back(self^, Ts... obj) safe {
    self.push_back(T(rel obj...));
    self.n = self.count();
  }
};

int main() safe {
  Vec<int> vec { };
  mut vec.emplace_back(1);
  return vec.count();
}
