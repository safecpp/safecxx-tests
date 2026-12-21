// As in Circle 226:
//  - a match arm that calls a [[noreturn]] function (std2::panic) has no
//    value, like a throw: it takes no part in the result type, with or
//    without '-> T', also when the call is dependent in a template;
//  - a match over a prvalue ('match(rel o)', 'match(f())') owns the
//    temporary, so its bindings are owned places that 'rel' can take.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s

#feature on safety

extern "C" [[noreturn]] void abort();
[[noreturn]] void die(const char* msg) safe { unsafe { abort(); } }

template<class T>
[[noreturn]] void die_with(T value) safe { unsafe { abort(); } }

template<class T+>
choice opt {
  default none,
  some(T);

  T or_panic(self) noexcept safe {
    return match(rel self) -> T {
      .some(t) => rel t;
      .none    => die_with((T*)nullptr);
    };
  }

  T expect(self, const char* msg) noexcept safe {
    return match(self) -> T {
      .some(t) => rel t;
      .none    => die(msg);
    };
  }
};

opt<int> make(int v) safe { return .some(v); }

int without_result_type() safe {
  opt<int> o = .some(1);
  return match(rel o) {
    .some(b) => rel b;
    .none => die("none");
  };
}

int from_call() safe {
  return match(make(2)) {
    .some(b) => rel b;
    .none => die("none");
  };
}

int main() safe {
  opt<int> a = .some(3);
  opt<int> b = .some(4);
  int r = without_result_type() + from_call() + a rel.or_panic() +
          b rel.expect("b");
  return r == 1 + 2 + 3 + 4 ? 0 : 1;
}

#ifdef ERRORS
void returns(int) safe;
int not_diverging() safe {
  opt<int> o = .some(1);
  return match(rel o) {
    .some(b) => rel b;   // expected-note {{earlier arm of type 'int' is here}}
    .none => returns(0); // expected-error {{match arm has type 'void', but an earlier arm has type 'int'}}
  };
}
#endif
