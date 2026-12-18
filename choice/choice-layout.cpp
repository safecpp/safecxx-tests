// A choice is stored as a tag, the smallest unsigned integer type that can
// index its alternatives, followed by a union of the payloads; a reference
// payload is stored as a pointer. Sizes match Circle build 226. A choice is
// not a class, union, enumeration or aggregate.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

choice NoPayload { a, b, c };
static_assert(sizeof(NoPayload) == 1);
static_assert(alignof(NoPayload) == 1);

choice CharInt { a(char), b(int) };
static_assert(sizeof(CharInt) == 8);
static_assert(alignof(CharInt) == 4);

choice CharDouble { a(char), b(double) };
static_assert(sizeof(CharDouble) == 16);

choice OneChar { a(char) };
static_assert(sizeof(OneChar) == 2);

choice Ref { a(int &), b };
static_assert(sizeof(Ref) == 2 * sizeof(void *));

choice Array { a(char[7]), b };
static_assert(sizeof(Array) == 8);

choice Empty { };
static_assert(sizeof(Empty) == 1);

// 256 alternatives still fit an 8-bit tag; 257 need 16 bits.
#define A4(p) p##0, p##1, p##2, p##3
#define A16(p) A4(p##0), A4(p##1), A4(p##2), A4(p##3)
#define A64(p) A16(p##0), A16(p##1), A16(p##2), A16(p##3)
#define A256(p) A64(p##0), A64(p##1), A64(p##2), A64(p##3)
choice Tag8 { A256(x) };
static_assert(sizeof(Tag8) == 1);
choice Tag16 { A256(x), extra };
static_assert(sizeof(Tag16) == 2);

template<class T> choice Opt { default none, some(T) };
static_assert(sizeof(Opt<char>) == 2);
static_assert(sizeof(Opt<int>) == 8);
static_assert(sizeof(Opt<double>) == 16);
static_assert(sizeof(Opt<Opt<int>>) == 12);

static_assert(!__is_class(CharInt));
static_assert(!__is_union(CharInt));
static_assert(!__is_enum(CharInt));
static_assert(!__is_aggregate(CharInt));
static_assert(!__is_aggregate(NoPayload));
static_assert(__is_trivially_copyable(CharInt));
