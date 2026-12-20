// __rel_read and __rel_write relocate as bytes, so they refuse what 'rel'
// refuses: a class defined without the safety feature that is not trivially
// copyable, and a pinned type. In a template the check is made when the
// template is instantiated, so a generic container that relocates its
// elements refuses such an element type, and an unevaluated use of
// __rel_read asks the question without relocating anything.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

struct Legacy {
  int *p;
  Legacy();
  Legacy(Legacy &&) noexcept;
  ~Legacy();
};

struct LegacyTrivial {
  int v;
};

#feature on safety

struct Pinned {
  int v;
  operator rel(Pinned) = delete;
};

struct Plain {
  int v;
  ~Plain();
};

void direct(Legacy* l, Pinned* p, LegacyTrivial* t, Plain* q) {
  Legacy a = __rel_read(l); // expected-error {{cannot relocate an object of type 'Legacy': the class is defined without the safety feature}}
  __rel_write(p, Pinned{1}); // expected-error {{cannot relocate an object of type 'Pinned', which is pinned}}
  LegacyTrivial b = __rel_read(t);
  Plain c = __rel_read(q);
  __rel_write(q, rel c);
}

template<class T>
void relocate(T* dst, T* src) {
  __rel_write(dst, __rel_read(src)); // expected-error {{cannot relocate an object of type 'Legacy'}}
}

template void relocate(Plain*, Plain*);
template void relocate(Legacy*, Legacy*); // expected-note {{in instantiation of}}

template<class T>
constexpr bool relocates_as_bytes_v = sizeof(__rel_read(static_cast<T*>(nullptr))) != 0; // expected-error {{cannot relocate an object of type 'Pinned', which is pinned}}

static_assert(relocates_as_bytes_v<int>);
static_assert(relocates_as_bytes_v<Plain>);
static_assert(relocates_as_bytes_v<Pinned>); // expected-note {{in instantiation of}}
