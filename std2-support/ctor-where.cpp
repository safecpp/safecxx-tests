// What std2::thread's constructor needs: a lifetime-parameter list with a
// where-clause on a constructor, 'thread/(where F: static, Args...: static)(F
// f, Args... args)'; Circle's '__is_lambda(T)'; and a tuple expression of a
// relocated pack, '(rel args... ,)'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T>
struct W {
  T t;
  W/(where T: static)(T x) safe : t(rel x) { }
};
W<int> w(1);

struct Thread {
  int n;
  template<class F+, class... Args+>
  Thread/(where F: static, Args...: static)(F f, Args... args) safe
    : n(0)
  {
    static_assert(!__is_lambda(F), "no lambdas");
    using tuple_type = (F, (Args...,));
    tuple_type tup { (rel f, (rel args... ,)) };
  }
};

static void work(int, long) safe { }
void start() safe {
  Thread t(work, 1, 2L);
}

// Out of line.
template<class T>
struct V {
  T t;
  V/(where T: static)(T x) safe;
};
template<class T>
V<T>::V/(where T: static)(T x) safe : t(rel x) { }
V<int> v(2);

const auto lambda = [](int x) { return x; };
static_assert(__is_lambda(decltype(lambda)));
static_assert(!__is_lambda(int));
static_assert(!__is_lambda(W<int>));
static_assert(!__is_lambda(decltype(lambda)*));

void start_lambda() safe {
  Thread t(lambda, 1); // expected-error@23 {{static assertion failed due to requirement '!__is_lambda((lambda at}}
                       // expected-note@-1 {{in instantiation of function template specialization}}
}
