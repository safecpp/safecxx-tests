// Constants that are members of constant structures and elements of
// constant tuples, nested both ways, as the bounds of arrays.
//
// Translated from rust-lang/rust tests/ui/consts/issue-19244.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <cstddef>

struct MyStruct { std::size_t field; };
struct Nested { MyStruct nested; };
struct Mix2 { ((std::size_t,),) nested; };

constexpr MyStruct STRUCT{42};
constexpr (std::size_t,) TUP = (std::size_t(43),);
constexpr Nested NESTED_S{MyStruct{5}};
constexpr ((std::size_t,),) NESTED_T = ((std::size_t(4),),);
constexpr ((Nested,),) MIX_1 = ((Nested{MyStruct{3}},),);
constexpr Mix2 MIX_2{((std::size_t(2),),)};
constexpr std::size_t INSTANT_1 = MyStruct{1}.field;
constexpr std::size_t INSTANT_2 = (std::size_t(7),).0;

[int; STRUCT.field] a{};
[int; TUP.0] b{};
[int; NESTED_S.nested.field] c{};
[int; NESTED_T.0.0] d{};
[int; MIX_1.0.0.nested.field] e{};
[int; MIX_2.nested.0.0] f{};
[int; INSTANT_1] g{};
[int; INSTANT_2] h{};
static_assert(a~length == 42 && b~length == 43 && c~length == 5 && d~length == 4);
static_assert(e~length == 3 && f~length == 2 && g~length == 1 && h~length == 7);
