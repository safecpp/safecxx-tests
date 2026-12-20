// As in Circle 226, a non-static data member named '__phantom_data' is
// phantom data: it lets the type system see its type (its lifetimes, for
// drop check and send/sync) but has no storage and imposes no alignment,
// and is never initialized, copied or destroyed. Its type need not be
// default-constructible, copyable or trivially destructible. A phantom
// mutable borrow makes the class unique, as a member of borrow type does.
// Also: a choice uses a lifetime parameter that only its alternatives name.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

int drops = 0;

struct counted {
  counted() = delete;
  counted(const counted&) = delete;
  ~counted() { ++drops; }
};

template<class T>
struct box {
  T* unsafe p_;
  T __phantom_data;
  box(T* p) noexcept : p_(p) { }
};

template<class T>
struct iter/(a) {
  T* unsafe p_;
  T^/a __phantom_data;
  iter(T* p) noexcept : p_(p) { }
  T get(self) noexcept { unsafe { return *self.p_; } }
};

struct plain {
  counted __phantom_data;
  int x;
};

static_assert(sizeof(box<counted>) == sizeof(void*));
static_assert(sizeof(box<long double>) == sizeof(void*));
static_assert(alignof(box<long double>) == alignof(void*));
static_assert(sizeof(iter<int>) == sizeof(void*));
static_assert(sizeof(plain) == sizeof(int));
static_assert(__is_trivially_copyable(box<counted>));
static_assert(__is_trivially_destructible(plain));

template<class T+>
choice cow/(a) {
  owned(T),
  borrowed(T const^/a)
};

int main() {
  {
    box<counted> b(nullptr);
    box<counted> b2 = b;
    plain p { };
    p.x = 3;
    if (p.x != 3 || b2.p_)
      return 1;
  }
  if (drops != 0)
    return 2;

  int v = 7;
  iter<int> i(&v);
  // A phantom mutable borrow makes iter unique, so get(self) takes it by
  // relocation (phantom-borrow-copy.cpp).
  if ((rel i).get() != 7)
    return 3;

  cow<int> c = .owned(5);
  return 0;
}
