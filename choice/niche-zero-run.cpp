// As in Circle 226, a choice of exactly two alternatives, one without a
// payload and one whose payload is a [[safety::niche_zero]] class, has no
// tag: the alternative without a payload is a zero first pointer-sized word
// of the payload. Other choices keep their tag, including one that holds such
// a choice (the niche isn't reused).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

extern "C" void abort();
extern "C" void *malloc(decltype(sizeof 0));
extern "C" void free(void *);
static void check(bool OK) {
  if (!OK)
    abort();
}

int Live = 0;

static int *make_int(int v) {
  int *p = (int *)malloc(sizeof(int));
  *p = v;
  return p;
}

struct [[safety::niche_zero]] own {
  int *p;
  explicit own(int v) : p(make_int(v)) { ++Live; }
  own(const own &o) : p(make_int(*o.p)) { ++Live; }
  ~own() {
    free(p);
    --Live;
  }
};

// Smaller than a pointer: no niche.
struct [[safety::niche_zero]] small { char c; };
struct plain { int *p; };

template<class T> choice opt { default none, some(T) };
// The alternative with the payload first.
template<class T> choice rev { some(T), default none };
choice three { a, b, c(own) };

static_assert(sizeof(opt<own>) == sizeof(own));
static_assert(sizeof(rev<own>) == sizeof(own));
static_assert(alignof(opt<own>) == alignof(own));
static_assert(sizeof(opt<plain>) == 2 * sizeof(void *));
static_assert(sizeof(opt<small>) == 2);
static_assert(sizeof(opt<opt<own>>) == 2 * sizeof(void *));
static_assert(sizeof(three) == 2 * sizeof(void *));

template<class C>
int get(const C &c) {
  return match(c) {
    .some(x) => *x.p;
    .none => -1;
  };
}

static void *first_word(const void *p) { return *(void *const *)p; }

int main() {
  {
    opt<own> a = .some(own(5));
    check(get(a) == 5);
    check(first_word(&a) != nullptr);

    opt<own> n = .none;
    check(get(n) == -1);
    check(first_word(&n) == nullptr);

    opt<own> d;
    check(get(d) == -1);

    opt<own> b = cpy a;
    check(get(b) == 5);
    check(first_word(&b) != first_word(&a));
    opt<own> e = cpy n;
    check(get(e) == -1);

    rev<own> r = .some(own(7));
    check(get(r) == 7);
    rev<own> rn;
    check(get(rn) == -1);
    check(first_word(&rn) == nullptr);

    opt<opt<own>> nn = .some(.some(own(9)));
    check(match(nn) { .some(.some(x)) => *x.p; _ => -1; } == 9);
    opt<opt<own>> ns = .some(.none);
    check(match(ns) { .some(.none) => 1; _ => -1; } == 1);

    check(Live == 4);
    b = .none;
    check(get(b) == -1);
    check(Live == 3);
    b = cpy a;
    check(get(b) == 5);
    check(Live == 4);
  }
  check(Live == 0);
  return 0;
}
