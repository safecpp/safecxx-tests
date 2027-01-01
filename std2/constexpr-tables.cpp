// Tables of cases for std2 functions that have an exact specification:
// well-formed UTF-8, UTF-16 and UTF-32, std2::parse of an integer, std2::sort
// and the checked arithmetic of int. Each answer was worked out by
// test/tools/gen-constexpr-tables.py, in Python, and each case is checked in
// a constant expression and again when the program runs. The script, the
// constant evaluator and the compiled code must agree.
//
// Written by: python3 test/tools/gen-constexpr-tables.py --seed 1 --count 150
// Don't edit the tables: change the script and run it again.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -fconstexpr-steps=20000000 -Xclang -verify %s
// RUN: %safecxx -std=c++20 -O1 %s -lstdc++ -o %t && %t
// expected-no-diagnostics

#feature on safety
#include <std2.h>
#include <cstdio>

// Whether n bytes are well-formed UTF-8.
constexpr bool utf8(const char* p, std::size_t n) {
  return std2::string_view::is_valid_utf(std2::slice_from_raw_parts(p, n));
}

template<std::size_t N>
struct units16 { char16_t u[N]; };
template<std::size_t N>
constexpr bool utf16(units16<N> units) {
  return std2::u16string_view::is_valid_utf(std2::slice_from_raw_parts(units.u, N));
}
constexpr bool utf16_empty() {
  return std2::u16string_view::is_valid_utf(
      std2::slice_from_raw_parts(static_cast<const char16_t*>(nullptr), 0));
}

template<std::size_t N>
struct units32 { char32_t u[N]; };
template<std::size_t N>
constexpr bool utf32(units32<N> units) {
  return std2::u32string_view::is_valid_utf(std2::slice_from_raw_parts(units.u, N));
}

// Whether parse<T> of the text gives the error numbered 1 to 3 (empty,
// invalid, overflow), or for 0 the value.
template<class T>
constexpr bool parsed(std2::string_view text, int error, T value) safe {
  return match(std2::parse<T>(text)) -> bool {
    .ok(v) => error == 0 && v == value;
    .err(e) => error == static_cast<int>(e) + 1;
  };
}

template<std::size_t N>
struct ints { int v[N]; };
// Whether sorting the first array gives the second.
template<std::size_t N>
constexpr bool sorts(ints<N> values, ints<N> sorted) {
  std2::sort(std2::slice_from_raw_parts(values.v, N));
  for (std::size_t i = 0; i < N; ++i)
    if (values.v[i] != sorted.v[i]) return false;
  return true;
}

constexpr bool agrees(std2::optional<int> got, bool fits, int value) safe {
  return match(got) -> bool { .some(v) => fits && v == value; .none => !fits; };
}
constexpr bool checked_add(int a, int b, bool fits, int value) safe {
  return agrees(std2::checked_add(a, b), fits, value);
}
constexpr bool checked_sub(int a, int b, bool fits, int value) safe {
  return agrees(std2::checked_sub(a, b), fits, value);
}
constexpr bool checked_mul(int a, int b, bool fits, int value) safe {
  return agrees(std2::checked_mul(a, b), fits, value);
}

#define IN_A_CONSTANT_EXPRESSION(...) static_assert(__VA_ARGS__);
// Not inlined, so that the compiler can't work a case out beforehand.
[[gnu::noinline]] static int check(bool holds, const char* text) {
  if (!holds) std::printf("when run: %s\n", text);
  return holds ? 0 : 1;
}
#define WHEN_RUN(...) failed += check(__VA_ARGS__, #__VA_ARGS__);

#define UTF8(CASE) \
  CASE(utf8("", 0) == true) \
  CASE(utf8("\141", 1) == true) \
  CASE(utf8("\177", 1) == true) \
  CASE(utf8("\200", 1) == false) \
  CASE(utf8("\277", 1) == false) \
  CASE(utf8("\300\200", 2) == false) \
  CASE(utf8("\301\277", 2) == false) \
  CASE(utf8("\302\200", 2) == true) \
  CASE(utf8("\337\277", 2) == true) \
  CASE(utf8("\302", 1) == false) \
  CASE(utf8("\302\177", 2) == false) \
  CASE(utf8("\302\300", 2) == false) \
  CASE(utf8("\340\200\200", 3) == false) \
  CASE(utf8("\340\237\277", 3) == false) \
  CASE(utf8("\340\240\200", 3) == true) \
  CASE(utf8("\341\200\200", 3) == true) \
  CASE(utf8("\354\277\277", 3) == true) \
  CASE(utf8("\355\237\277", 3) == true) \
  CASE(utf8("\355\240\200", 3) == false) \
  CASE(utf8("\355\277\277", 3) == false) \
  CASE(utf8("\356\200\200", 3) == true) \
  CASE(utf8("\357\277\277", 3) == true) \
  CASE(utf8("\342\202", 2) == false) \
  CASE(utf8("\342\202\254", 3) == true) \
  CASE(utf8("\342\050\241", 3) == false) \
  CASE(utf8("\342\202\050", 3) == false) \
  CASE(utf8("\360\200\200\200", 4) == false) \
  CASE(utf8("\360\217\277\277", 4) == false) \
  CASE(utf8("\360\220\200\200", 4) == true) \
  CASE(utf8("\361\200\200\200", 4) == true) \
  CASE(utf8("\363\277\277\277", 4) == true) \
  CASE(utf8("\364\200\200\200", 4) == true) \
  CASE(utf8("\364\217\277\277", 4) == true) \
  CASE(utf8("\364\220\200\200", 4) == false) \
  CASE(utf8("\365\200\200\200", 4) == false) \
  CASE(utf8("\367\277\277\277", 4) == false) \
  CASE(utf8("\370\210\200\200\200", 5) == false) \
  CASE(utf8("\374\204\200\200\200\200", 6) == false) \
  CASE(utf8("\376", 1) == false) \
  CASE(utf8("\377", 1) == false) \
  CASE(utf8("\360\237\230", 3) == false) \
  CASE(utf8("\360\237\230\200", 4) == true) \
  CASE(utf8("\360\050\214\274", 4) == false) \
  CASE(utf8("\360\220\050\274", 4) == false) \
  CASE(utf8("\360\050\214\050", 4) == false) \
  CASE(utf8("\141\303\251\142", 4) == true) \
  CASE(utf8("\303\251\303", 3) == false) \
  CASE(utf8("\141\142\000\143\144", 5) == true) \
  CASE(utf8("\000", 1) == true) \
  CASE(utf8("\303\251\342\202\254\360\237\230\200", 9) == true) \
  CASE(utf8("\357\273\277\141\142\143", 6) == true) \
  CASE(utf8("\200", 1) == false) \
  CASE(utf8("\201", 1) == false) \
  CASE(utf8("\202", 1) == false) \
  CASE(utf8("\203", 1) == false) \
  CASE(utf8("\204", 1) == false) \
  CASE(utf8("\205", 1) == false) \
  CASE(utf8("\206", 1) == false) \
  CASE(utf8("\207", 1) == false) \
  CASE(utf8("\210", 1) == false) \
  CASE(utf8("\211", 1) == false) \
  CASE(utf8("\212", 1) == false) \
  CASE(utf8("\213", 1) == false) \
  CASE(utf8("\214", 1) == false) \
  CASE(utf8("\215", 1) == false) \
  CASE(utf8("\216", 1) == false) \
  CASE(utf8("\217", 1) == false) \
  CASE(utf8("\220", 1) == false) \
  CASE(utf8("\221", 1) == false) \
  CASE(utf8("\222", 1) == false) \
  CASE(utf8("\223", 1) == false) \
  CASE(utf8("\224", 1) == false) \
  CASE(utf8("\225", 1) == false) \
  CASE(utf8("\226", 1) == false) \
  CASE(utf8("\227", 1) == false) \
  CASE(utf8("\230", 1) == false) \
  CASE(utf8("\231", 1) == false) \
  CASE(utf8("\232", 1) == false) \
  CASE(utf8("\233", 1) == false) \
  CASE(utf8("\234", 1) == false) \
  CASE(utf8("\235", 1) == false) \
  CASE(utf8("\236", 1) == false) \
  CASE(utf8("\237", 1) == false) \
  CASE(utf8("\240", 1) == false) \
  CASE(utf8("\241", 1) == false) \
  CASE(utf8("\242", 1) == false) \
  CASE(utf8("\243", 1) == false) \
  CASE(utf8("\244", 1) == false) \
  CASE(utf8("\245", 1) == false) \
  CASE(utf8("\246", 1) == false) \
  CASE(utf8("\247", 1) == false) \
  CASE(utf8("\250", 1) == false) \
  CASE(utf8("\251", 1) == false) \
  CASE(utf8("\252", 1) == false) \
  CASE(utf8("\253", 1) == false) \
  CASE(utf8("\254", 1) == false) \
  CASE(utf8("\255", 1) == false) \
  CASE(utf8("\256", 1) == false) \
  CASE(utf8("\257", 1) == false) \
  CASE(utf8("\260", 1) == false) \
  CASE(utf8("\261", 1) == false) \
  CASE(utf8("\262", 1) == false) \
  CASE(utf8("\263", 1) == false) \
  CASE(utf8("\264", 1) == false) \
  CASE(utf8("\265", 1) == false) \
  CASE(utf8("\266", 1) == false) \
  CASE(utf8("\267", 1) == false) \
  CASE(utf8("\270", 1) == false) \
  CASE(utf8("\271", 1) == false) \
  CASE(utf8("\272", 1) == false) \
  CASE(utf8("\273", 1) == false) \
  CASE(utf8("\274", 1) == false) \
  CASE(utf8("\275", 1) == false) \
  CASE(utf8("\276", 1) == false) \
  CASE(utf8("\277", 1) == false) \
  CASE(utf8("\300\040", 2) == false) \
  CASE(utf8("\301\040", 2) == false) \
  CASE(utf8("\302\040", 2) == false) \
  CASE(utf8("\303\040", 2) == false) \
  CASE(utf8("\304\040", 2) == false) \
  CASE(utf8("\305\040", 2) == false) \
  CASE(utf8("\306\040", 2) == false) \
  CASE(utf8("\307\040", 2) == false) \
  CASE(utf8("\310\040", 2) == false) \
  CASE(utf8("\311\040", 2) == false) \
  CASE(utf8("\312\040", 2) == false) \
  CASE(utf8("\313\040", 2) == false) \
  CASE(utf8("\314\040", 2) == false) \
  CASE(utf8("\315\040", 2) == false) \
  CASE(utf8("\316\040", 2) == false) \
  CASE(utf8("\317\040", 2) == false) \
  CASE(utf8("\320\040", 2) == false) \
  CASE(utf8("\321\040", 2) == false) \
  CASE(utf8("\322\040", 2) == false) \
  CASE(utf8("\323\040", 2) == false) \
  CASE(utf8("\324\040", 2) == false) \
  CASE(utf8("\325\040", 2) == false) \
  CASE(utf8("\326\040", 2) == false) \
  CASE(utf8("\327\040", 2) == false) \
  CASE(utf8("\330\040", 2) == false) \
  CASE(utf8("\331\040", 2) == false) \
  CASE(utf8("\332\040", 2) == false) \
  CASE(utf8("\333\040", 2) == false) \
  CASE(utf8("\334\040", 2) == false) \
  CASE(utf8("\335\040", 2) == false) \
  CASE(utf8("\336\040", 2) == false) \
  CASE(utf8("\337\040", 2) == false) \
  CASE(utf8("\340\040", 2) == false) \
  CASE(utf8("\341\040", 2) == false) \
  CASE(utf8("\342\040", 2) == false) \
  CASE(utf8("\343\040", 2) == false) \
  CASE(utf8("\344\040", 2) == false) \
  CASE(utf8("\345\040", 2) == false) \
  CASE(utf8("\346\040", 2) == false) \
  CASE(utf8("\347\040", 2) == false) \
  CASE(utf8("\350\040", 2) == false) \
  CASE(utf8("\351\040", 2) == false) \
  CASE(utf8("\352\040", 2) == false) \
  CASE(utf8("\353\040", 2) == false) \
  CASE(utf8("\354\040", 2) == false) \
  CASE(utf8("\355\040", 2) == false) \
  CASE(utf8("\356\040", 2) == false) \
  CASE(utf8("\357\040", 2) == false) \
  CASE(utf8("\360\040", 2) == false) \
  CASE(utf8("\361\040", 2) == false) \
  CASE(utf8("\362\040", 2) == false) \
  CASE(utf8("\363\040", 2) == false) \
  CASE(utf8("\364\040", 2) == false) \
  CASE(utf8("\365\040", 2) == false) \
  CASE(utf8("\366\040", 2) == false) \
  CASE(utf8("\367\040", 2) == false) \
  CASE(utf8("\370\040", 2) == false) \
  CASE(utf8("\371\040", 2) == false) \
  CASE(utf8("\372\040", 2) == false) \
  CASE(utf8("\373\040", 2) == false) \
  CASE(utf8("\374\040", 2) == false) \
  CASE(utf8("\375\040", 2) == false) \
  CASE(utf8("\376\040", 2) == false) \
  CASE(utf8("\377\040", 2) == false) \
  CASE(utf8("\303", 1) == false) \
  CASE(utf8("\342\202", 2) == false) \
  CASE(utf8("\360\237\230", 3) == false) \
  CASE(utf8("\370\210\200\200", 4) == false) \
  CASE(utf8("\374\204\200\200\200", 5) == false) \
  CASE(utf8("\337", 1) == false) \
  CASE(utf8("\357\277", 2) == false) \
  CASE(utf8("\367\277\277", 3) == false) \
  CASE(utf8("\376", 1) == false) \
  CASE(utf8("\377", 1) == false) \
  CASE(utf8("\376\376\377\377", 4) == false) \
  CASE(utf8("\300\257", 2) == false) \
  CASE(utf8("\340\200\257", 3) == false) \
  CASE(utf8("\360\200\200\257", 4) == false) \
  CASE(utf8("\370\200\200\200\257", 5) == false) \
  CASE(utf8("\374\200\200\200\200\257", 6) == false) \
  CASE(utf8("\300\200", 2) == false) \
  CASE(utf8("\340\200\200", 3) == false) \
  CASE(utf8("\360\200\200\200", 4) == false) \
  CASE(utf8("\370\200\200\200\200", 5) == false) \
  CASE(utf8("\374\200\200\200\200\200", 6) == false) \
  CASE(utf8("\301\277", 2) == false) \
  CASE(utf8("\340\237\277", 3) == false) \
  CASE(utf8("\360\217\277\277", 4) == false) \
  CASE(utf8("\370\207\277\277\277", 5) == false) \
  CASE(utf8("\374\203\277\277\277\277", 6) == false) \
  CASE(utf8("\355\240\200", 3) == false) \
  CASE(utf8("\355\255\277", 3) == false) \
  CASE(utf8("\355\256\200", 3) == false) \
  CASE(utf8("\355\257\277", 3) == false) \
  CASE(utf8("\355\260\200", 3) == false) \
  CASE(utf8("\355\276\200", 3) == false) \
  CASE(utf8("\355\277\277", 3) == false) \
  CASE(utf8("\355\240\200\355\260\200", 6) == false) \
  CASE(utf8("\355\257\277\355\277\277", 6) == false) \
  CASE(utf8("\000", 1) == true) \
  CASE(utf8("\302\200", 2) == true) \
  CASE(utf8("\340\240\200", 3) == true) \
  CASE(utf8("\360\220\200\200", 4) == true) \
  CASE(utf8("\177", 1) == true) \
  CASE(utf8("\337\277", 2) == true) \
  CASE(utf8("\357\277\277", 3) == true) \
  CASE(utf8("\364\217\277\277", 4) == true) \
  CASE(utf8("\357\277\276", 3) == true) \
  CASE(utf8("\357\277\275", 3) == true) \
  CASE(utf8("\356\200\200", 3) == true) \
  CASE(utf8("\364\220\200\200", 4) == false) \
  CASE(utf8("\342\202\254", 3) == true) \
  CASE(utf8("\377\360\237\230\200\303\251\200", 8) == false) \
  CASE(utf8("\364\141\364\220\342\202\254", 7) == false) \
  CASE(utf8("\064\242", 2) == false) \
  CASE(utf8("\141", 1) == true) \
  CASE(utf8("\156\330\016\161", 4) == false) \
  CASE(utf8("\167\260\166\160", 4) == false) \
  CASE(utf8("\013\325\063", 3) == false) \
  CASE(utf8("\200\355\240\240", 4) == false) \
  CASE(utf8("\141\233\221\377", 4) == false) \
  CASE(utf8("\311\021\365\174\316", 5) == false) \
  CASE(utf8("\360\360", 2) == false) \
  CASE(utf8("\302", 1) == false) \
  CASE(utf8("\275\372\017\360", 4) == false) \
  CASE(utf8("\302\302\240\340", 4) == false) \
  CASE(utf8("\166\317", 2) == false) \
  CASE(utf8("\264\353\211\002\304", 5) == false) \
  CASE(utf8("\102\151\332\034\366", 5) == false) \
  CASE(utf8("\146\323\370\266\324", 5) == false) \
  CASE(utf8("\364\220\141\340", 4) == false) \
  CASE(utf8("\134\056\202\020\044", 5) == false) \
  CASE(utf8("\364\220", 2) == false) \
  CASE(utf8("\340\342\202\254\200", 5) == false) \
  CASE(utf8("\260\224", 2) == false) \
  CASE(utf8("\342\202\254\240", 4) == false) \
  CASE(utf8("\226\350\244", 3) == false) \
  CASE(utf8("\141", 1) == true) \
  CASE(utf8("\364\303\251\342\202\254", 6) == false) \
  CASE(utf8("\364\141", 2) == false) \
  CASE(utf8("\277\000\302\364\220", 5) == false) \
  CASE(utf8("\160\346\162\017", 4) == false) \
  CASE(utf8("\364\000\355", 3) == false) \
  CASE(utf8("\000\355", 2) == false) \
  CASE(utf8("\355", 1) == false) \
  CASE(utf8("\121\325\201", 3) == true) \
  CASE(utf8("\303\251", 2) == true) \
  CASE(utf8("\353\127\023\301\146", 5) == false) \
  CASE(utf8("\364\303\251", 3) == false) \
  CASE(utf8("\355\240\377\141", 4) == false) \
  CASE(utf8("\355\141\302\303\251", 5) == false) \
  CASE(utf8("\105\255\333\155\210", 5) == false) \
  CASE(utf8("\260\370\170\041", 4) == false) \
  CASE(utf8("\104", 1) == true) \
  CASE(utf8("\342\202\254\355\240", 5) == false) \
  CASE(utf8("\274\255\256", 3) == false) \
  CASE(utf8("\377\277", 2) == false) \
  CASE(utf8("\244", 1) == false) \
  CASE(utf8("\360\237\230\200", 4) == true) \
  CASE(utf8("\100\256", 2) == false) \
  CASE(utf8("\177\340\177\342\202\254", 6) == false) \
  CASE(utf8("\200\364\220\342\202\254", 6) == false) \
  CASE(utf8("\355", 1) == false) \
  CASE(utf8("\177", 1) == true) \
  CASE(utf8("\303\251", 2) == true) \
  CASE(utf8("\302\200\364\220\302", 5) == false) \
  CASE(utf8("\064\336", 2) == false) \
  CASE(utf8("\226\201\364\241", 4) == false) \
  CASE(utf8("\000\141\141", 3) == true) \
  CASE(utf8("\243\346\310", 3) == false) \
  CASE(utf8("\177", 1) == true) \
  CASE(utf8("\351\071\200\156\360", 5) == false) \
  CASE(utf8("\135\152\235", 3) == false) \
  CASE(utf8("\177\342\202\254\177", 5) == true) \
  CASE(utf8("\056\255\164\307", 4) == false) \
  CASE(utf8("\247", 1) == false) \
  CASE(utf8("\340\355\240\200", 4) == false) \
  CASE(utf8("\057\175\160\012\174", 5) == true) \
  CASE(utf8("\177\177\141", 3) == true) \
  CASE(utf8("\267\374\360", 3) == false) \
  CASE(utf8("\063\247", 2) == false) \
  CASE(utf8("\302\277", 2) == true) \
  CASE(utf8("\234\066\226", 3) == false) \
  CASE(utf8("\277\000", 2) == false) \
  CASE(utf8("\151\133\231\335\120", 5) == false) \
  CASE(utf8("\342\202\254\177", 4) == true) \
  CASE(utf8("\334\200\340\350", 4) == false) \
  CASE(utf8("\302\342\202\254\377", 5) == false) \
  CASE(utf8("\141\000\360\277", 4) == false) \
  CASE(utf8("\204\215", 2) == false) \
  CASE(utf8("\302\177\340\377", 4) == false) \
  CASE(utf8("\240\364\220\340", 4) == false) \
  CASE(utf8("\377\340\364\355\240", 5) == false) \
  CASE(utf8("\160\030\044", 3) == true) \
  CASE(utf8("\121\150\237", 3) == false) \
  CASE(utf8("\360\302\364\220", 4) == false) \
  CASE(utf8("\301", 1) == false) \
  CASE(utf8("\364\303\251\000", 4) == false) \
  CASE(utf8("\360\360\237\230\200\240\302", 7) == false) \
  CASE(utf8("\056", 1) == true) \
  CASE(utf8("\210", 1) == false) \
  CASE(utf8("\107", 1) == true) \
  CASE(utf8("\051\343\173\303\335", 5) == false) \
  CASE(utf8("\364\220\277\377", 4) == false) \
  CASE(utf8("\334", 1) == false) \
  CASE(utf8("\074\227\216\177", 4) == false) \
  CASE(utf8("\303\251", 2) == true) \
  CASE(utf8("\012\017\174\205\151", 5) == false) \
  CASE(utf8("\303\251\342\202\254", 5) == true) \
  CASE(utf8("\364\220\302\360", 4) == false) \
  CASE(utf8("\303\251", 2) == true) \
  CASE(utf8("\150\221\067\014", 4) == false) \
  CASE(utf8("\355", 1) == false) \
  CASE(utf8("\046\277", 2) == false) \
  CASE(utf8("\337\266\245", 3) == false) \
  CASE(utf8("\364\220\360\355\360\237\230\200", 8) == false) \
  CASE(utf8("\200\360\237\230\200\360\237\230\200\303\251", 11) == false) \
  CASE(utf8("\145\354\321", 3) == false) \
  CASE(utf8("\127\346\145", 3) == false) \
  CASE(utf8("\360\237\230\200", 4) == true) \
  CASE(utf8("\254\042\374\176", 4) == false) \
  CASE(utf8("\012\320\117", 3) == false) \
  CASE(utf8("\212\133\045\005", 4) == false) \
  CASE(utf8("\364\355\277", 3) == false) \
  CASE(utf8("\377\302\364\220", 4) == false) \
  CASE(utf8("\062\330\043", 3) == false) \
  CASE(utf8("\141\302\240\302", 4) == false) \
  CASE(utf8("\215\233\152\152", 4) == false) \
  CASE(utf8("\342\202\254\177\177", 5) == true) \
  CASE(utf8("\274\357\031\126\230", 5) == false) \
  CASE(utf8("\212\266\166\310\314", 5) == false) \
  CASE(utf8("\355\240\340\342\202\254", 6) == false) \
  CASE(utf8("\017\316", 2) == false) \
  CASE(utf8("\340\342\202\254\303\251\177", 7) == false) \
  CASE(utf8("\343\113", 2) == false) \
  CASE(utf8("\353\123\106", 3) == false) \
  CASE(utf8("\270\236\315\173", 4) == false) \
  CASE(utf8("\355\177", 2) == false) \
  CASE(utf8("\355\240\377\200\302", 5) == false) \
  CASE(utf8("\303\251", 2) == true) \
  CASE(utf8("\342\257\214\074", 4) == true) \
  CASE(utf8("\060\161", 2) == true) \
  CASE(utf8("\364\220\360\237\230\200\302\340", 8) == false) \
  CASE(utf8("\364\220\360\237\230\200\303\251", 8) == false) \
  CASE(utf8("\355\240\377\200", 4) == false) \
  CASE(utf8("\027", 1) == true) \
  CASE(utf8("\377", 1) == false) \
  CASE(utf8("\355\303\251\360\237\230\200\302", 8) == false) \
  CASE(utf8("\017\007", 2) == true) \
  CASE(utf8("\360\237\230\200", 4) == true) \
  CASE(utf8("\364\220", 2) == false) \
  CASE(utf8("\007\022\037", 3) == true) \
  CASE(utf8("\025\214", 2) == false) \
  CASE(utf8("\056\141\016\377", 4) == false) \
  CASE(utf8("\142\345\307", 3) == false) \
  CASE(utf8("\342\202\254\340\340", 5) == false) \
  CASE(utf8("\360\364", 2) == false) \
  CASE(utf8("\037\264\323\146\331", 5) == false) \
  CASE(utf8("\210", 1) == false) \
  CASE(utf8("\200", 1) == false) \
  CASE(utf8("\277", 1) == false) \

UTF8(IN_A_CONSTANT_EXPRESSION)
static int run_utf8() {
  int failed = 0;
  UTF8(WHEN_RUN)
  return failed;
}

#define UTF16(CASE) \
  CASE(utf16_empty() == true) \
  CASE(utf16<1>({0x0041}) == true) \
  CASE(utf16<1>({0xd7ff}) == true) \
  CASE(utf16<1>({0xd800}) == false) \
  CASE(utf16<1>({0xdbff}) == false) \
  CASE(utf16<1>({0xdc00}) == false) \
  CASE(utf16<1>({0xdfff}) == false) \
  CASE(utf16<1>({0xe000}) == true) \
  CASE(utf16<1>({0xffff}) == true) \
  CASE(utf16<2>({0xd800, 0xdc00}) == true) \
  CASE(utf16<2>({0xdbff, 0xdfff}) == true) \
  CASE(utf16<2>({0xd800, 0xd800}) == false) \
  CASE(utf16<2>({0xdc00, 0xd800}) == false) \
  CASE(utf16<2>({0xd800, 0x0041}) == false) \
  CASE(utf16<2>({0x0041, 0xd800}) == false) \
  CASE(utf16<3>({0xd83d, 0xde00, 0x0041}) == true) \
  CASE(utf16<3>({0x0041, 0xdc00, 0x0042}) == false) \
  CASE(utf16<1>({0xd800}) == false) \
  CASE(utf16<4>({0x0041, 0x0041, 0x007f, 0xffff}) == true) \
  CASE(utf16<4>({0xffff, 0xdc00, 0x007f, 0xdc00}) == false) \
  CASE(utf16<1>({0xd7ff}) == true) \
  CASE(utf16<1>({0xe000}) == true) \
  CASE(utf16<2>({0xdfff, 0xe000}) == false) \
  CASE(utf16<1>({0xffff}) == true) \
  CASE(utf16<3>({0x007f, 0xdbff, 0xdc00}) == true) \
  CASE(utf16<1>({0xdbff}) == false) \
  CASE(utf16<1>({0xdfff}) == false) \
  CASE(utf16<1>({0xdbff}) == false) \
  CASE(utf16<3>({0xd7ff, 0xdbff, 0xdfff}) == true) \
  CASE(utf16<1>({0xdbff}) == false) \
  CASE(utf16<1>({0xdfff}) == false) \
  CASE(utf16<2>({0xffff, 0xffff}) == true) \
  CASE(utf16<2>({0xdc00, 0xdc00}) == false) \
  CASE(utf16<4>({0xe000, 0x007f, 0xd7ff, 0xe000}) == true) \
  CASE(utf16<1>({0xdbff}) == false) \
  CASE(utf16<2>({0xd800, 0xdc00}) == true) \
  CASE(utf16<4>({0xffff, 0xdc00, 0x007f, 0xdfff}) == false) \
  CASE(utf16<3>({0xd7ff, 0x007f, 0x0041}) == true) \
  CASE(utf16<3>({0xffff, 0xdc00, 0xdfff}) == false) \
  CASE(utf16<3>({0xdc00, 0xdc00, 0xdbff}) == false) \
  CASE(utf16<3>({0xffff, 0xffff, 0x0041}) == true) \
  CASE(utf16<1>({0xd7ff}) == true) \
  CASE(utf16<3>({0xdc00, 0xdc00, 0x007f}) == false) \
  CASE(utf16<4>({0xdbff, 0xe000, 0xe000, 0xdc00}) == false) \
  CASE(utf16<4>({0x007f, 0x0041, 0xd7ff, 0x0041}) == true) \
  CASE(utf16<4>({0xdbff, 0xd800, 0xdc00, 0xdc00}) == false) \
  CASE(utf16<3>({0xdfff, 0xdbff, 0xe000}) == false) \
  CASE(utf16<3>({0xffff, 0xffff, 0xd7ff}) == true) \
  CASE(utf16<1>({0xd7ff}) == true) \
  CASE(utf16<3>({0xd800, 0xd7ff, 0x007f}) == false) \
  CASE(utf16<2>({0xdfff, 0x0041}) == false) \
  CASE(utf16<1>({0xffff}) == true) \
  CASE(utf16<3>({0x007f, 0xd800, 0xdbff}) == false) \
  CASE(utf16<1>({0xffff}) == true) \
  CASE(utf16<1>({0x007f}) == true) \
  CASE(utf16<2>({0xd7ff, 0xffff}) == true) \
  CASE(utf16<4>({0x0041, 0xdc00, 0xe000, 0xdbff}) == false) \
  CASE(utf16<2>({0xd800, 0xe000}) == false) \
  CASE(utf16<2>({0xdfff, 0xe000}) == false) \
  CASE(utf16<3>({0xffff, 0xd800, 0xe000}) == false) \
  CASE(utf16<1>({0xdbff}) == false) \
  CASE(utf16<4>({0xd800, 0x0041, 0xffff, 0xdfff}) == false) \
  CASE(utf16<4>({0x007f, 0xdfff, 0xffff, 0xdfff}) == false) \
  CASE(utf16<1>({0xdc00}) == false) \
  CASE(utf16<4>({0x0041, 0xd800, 0xdbff, 0x0041}) == false) \
  CASE(utf16<1>({0xdbff}) == false) \
  CASE(utf16<3>({0xffff, 0xffff, 0xdbff}) == false) \
  CASE(utf16<4>({0xffff, 0xffff, 0xdfff, 0xdbff}) == false) \
  CASE(utf16<4>({0xdbff, 0xd7ff, 0xffff, 0xe000}) == false) \
  CASE(utf16<2>({0xffff, 0xd7ff}) == true) \
  CASE(utf16<3>({0x0041, 0xdfff, 0x0041}) == false) \
  CASE(utf16<3>({0xdfff, 0xdfff, 0xdbff}) == false) \
  CASE(utf16<1>({0x007f}) == true) \
  CASE(utf16<1>({0x0041}) == true) \
  CASE(utf16<4>({0xdbff, 0xe000, 0xdbff, 0xdc00}) == false) \

UTF16(IN_A_CONSTANT_EXPRESSION)
static int run_utf16() {
  int failed = 0;
  UTF16(WHEN_RUN)
  return failed;
}

#define UTF32(CASE) \
  CASE(utf32<1>({0x0u}) == true) \
  CASE(utf32<1>({0x41u}) == true) \
  CASE(utf32<1>({0xd7ffu}) == true) \
  CASE(utf32<1>({0xd800u}) == false) \
  CASE(utf32<1>({0xdfffu}) == false) \
  CASE(utf32<1>({0xe000u}) == true) \
  CASE(utf32<1>({0x10ffffu}) == true) \
  CASE(utf32<1>({0x110000u}) == false) \
  CASE(utf32<1>({0xffffffffu}) == false) \
  CASE(utf32<1>({0x7fffffffu}) == false) \
  CASE(utf32<1>({0x80000000u}) == false) \
  CASE(utf32<2>({0x41u, 0xd800u}) == false) \
  CASE(utf32<2>({0x1f600u, 0x41u}) == true) \
  CASE(utf32<3>({0x110000u, 0xe000u, 0x10ffffu}) == false) \
  CASE(utf32<2>({0x41u, 0x110000u}) == false) \
  CASE(utf32<2>({0xd7ffu, 0x10ffffu}) == true) \
  CASE(utf32<1>({0x0u}) == true) \
  CASE(utf32<1>({0xdfffu}) == false) \
  CASE(utf32<2>({0xd7ffu, 0x80000000u}) == false) \
  CASE(utf32<2>({0x10ffffu, 0xdfffu}) == false) \
  CASE(utf32<3>({0xdfffu, 0x10ffffu, 0xdfffu}) == false) \
  CASE(utf32<2>({0xe000u, 0x110000u}) == false) \
  CASE(utf32<1>({0x110000u}) == false) \
  CASE(utf32<2>({0x10ffffu, 0x41u}) == true) \
  CASE(utf32<1>({0xd7ffu}) == true) \
  CASE(utf32<1>({0xd7ffu}) == true) \
  CASE(utf32<1>({0x0u}) == true) \
  CASE(utf32<1>({0xdfffu}) == false) \
  CASE(utf32<1>({0x110000u}) == false) \
  CASE(utf32<1>({0x10ffffu}) == true) \
  CASE(utf32<3>({0xd7ffu, 0x0u, 0x41u}) == true) \
  CASE(utf32<2>({0x80000000u, 0x0u}) == false) \
  CASE(utf32<3>({0xd800u, 0x7fffffffu, 0x10ffffu}) == false) \
  CASE(utf32<2>({0x0u, 0xffffffffu}) == false) \
  CASE(utf32<1>({0x7fffffffu}) == false) \
  CASE(utf32<3>({0x10ffffu, 0xffffffffu, 0x41u}) == false) \
  CASE(utf32<2>({0xffffffffu, 0xdfffu}) == false) \
  CASE(utf32<1>({0x110000u}) == false) \
  CASE(utf32<3>({0x0u, 0xd800u, 0xffffffffu}) == false) \
  CASE(utf32<3>({0x41u, 0x10ffffu, 0x41u}) == true) \
  CASE(utf32<3>({0x110000u, 0xdfffu, 0xffffffffu}) == false) \
  CASE(utf32<3>({0x110000u, 0x10ffffu, 0x41u}) == false) \
  CASE(utf32<3>({0x110000u, 0x41u, 0xd7ffu}) == false) \
  CASE(utf32<2>({0x80000000u, 0xd800u}) == false) \
  CASE(utf32<1>({0x7fffffffu}) == false) \
  CASE(utf32<2>({0x10ffffu, 0x7fffffffu}) == false) \
  CASE(utf32<2>({0x110000u, 0xffffffffu}) == false) \
  CASE(utf32<3>({0xd800u, 0x80000000u, 0xe000u}) == false) \
  CASE(utf32<2>({0x41u, 0x0u}) == true) \
  CASE(utf32<3>({0xffffffffu, 0xe000u, 0xdfffu}) == false) \
  CASE(utf32<1>({0x7fffffffu}) == false) \
  CASE(utf32<3>({0x110000u, 0xdfffu, 0x41u}) == false) \
  CASE(utf32<1>({0x7fffffffu}) == false) \
  CASE(utf32<2>({0xdfffu, 0xd800u}) == false) \
  CASE(utf32<2>({0xd7ffu, 0xd7ffu}) == true) \
  CASE(utf32<2>({0xd800u, 0x10ffffu}) == false) \
  CASE(utf32<3>({0xffffffffu, 0x80000000u, 0x0u}) == false) \
  CASE(utf32<3>({0x80000000u, 0x7fffffffu, 0xd7ffu}) == false) \
  CASE(utf32<2>({0xdfffu, 0xdfffu}) == false) \
  CASE(utf32<2>({0xdfffu, 0xdfffu}) == false) \
  CASE(utf32<2>({0xd800u, 0x110000u}) == false) \
  CASE(utf32<2>({0x80000000u, 0x110000u}) == false) \
  CASE(utf32<1>({0xe000u}) == true) \
  CASE(utf32<1>({0x80000000u}) == false) \
  CASE(utf32<1>({0x80000000u}) == false) \
  CASE(utf32<3>({0x110000u, 0x7fffffffu, 0xd7ffu}) == false) \
  CASE(utf32<1>({0x7fffffffu}) == false) \
  CASE(utf32<2>({0x7fffffffu, 0xd7ffu}) == false) \
  CASE(utf32<3>({0xd800u, 0xe000u, 0x80000000u}) == false) \
  CASE(utf32<2>({0x110000u, 0xe000u}) == false) \
  CASE(utf32<1>({0xd7ffu}) == true) \
  CASE(utf32<1>({0xdfffu}) == false) \
  CASE(utf32<1>({0x41u}) == true) \
  CASE(utf32<3>({0x7fffffffu, 0x0u, 0x80000000u}) == false) \
  CASE(utf32<1>({0xffffffffu}) == false) \

UTF32(IN_A_CONSTANT_EXPRESSION)
static int run_utf32() {
  int failed = 0;
  UTF32(WHEN_RUN)
  return failed;
}

#define PARSE(CASE) \
  CASE(parsed<int>("", 1, 0)) \
  CASE(parsed<unsigned>("0", 0, 0u)) \
  CASE(parsed<long long>("-0", 0, 0LL)) \
  CASE(parsed<unsigned char>("+0", 0, 0)) \
  CASE(parsed<short>("+", 2, 0)) \
  CASE(parsed<int>("-", 2, 0)) \
  CASE(parsed<unsigned>("+-1", 2, 0u)) \
  CASE(parsed<long long>("-+1", 2, 0LL)) \
  CASE(parsed<unsigned char>("--1", 2, 0)) \
  CASE(parsed<short>("++1", 2, 0)) \
  CASE(parsed<int>("007", 0, 7)) \
  CASE(parsed<unsigned>(" 1", 2, 0u)) \
  CASE(parsed<long long>("1 ", 2, 0LL)) \
  CASE(parsed<unsigned char>("1x", 2, 0)) \
  CASE(parsed<short>("x1", 2, 0)) \
  CASE(parsed<int>("0x10", 2, 0)) \
  CASE(parsed<unsigned>("1e3", 2, 0u)) \
  CASE(parsed<long long>("1.0", 2, 0LL)) \
  CASE(parsed<unsigned char>("2147483647", 3, 0)) \
  CASE(parsed<short>("2147483648", 3, 0)) \
  CASE(parsed<int>("-2147483648", 0, (-2147483647 - 1))) \
  CASE(parsed<unsigned>("-2147483649", 2, 0u)) \
  CASE(parsed<long long>("4294967295", 0, 4294967295LL)) \
  CASE(parsed<unsigned char>("4294967296", 3, 0)) \
  CASE(parsed<short>("9223372036854775807", 3, 0)) \
  CASE(parsed<int>("9223372036854775808", 3, 0)) \
  CASE(parsed<unsigned>("-9223372036854775808", 2, 0u)) \
  CASE(parsed<long long>("-9223372036854775809", 3, 0LL)) \
  CASE(parsed<unsigned char>("255", 0, 255)) \
  CASE(parsed<short>("256", 0, 256)) \
  CASE(parsed<int>("-1", 0, -1)) \
  CASE(parsed<unsigned>("32767", 0, 32767u)) \
  CASE(parsed<long long>("32768", 0, 32768LL)) \
  CASE(parsed<unsigned char>("-32768", 2, 0)) \
  CASE(parsed<short>("-32769", 3, 0)) \
  CASE(parsed<int>("99999999999999999999999999", 3, 0)) \
  CASE(parsed<unsigned>("99999999999999999999999999x", 2, 0u)) \
  CASE(parsed<long long>("00000000000000000000000000001", 0, 1LL)) \
  CASE(parsed<unsigned char>("-00000000000000000000000000001", 2, 0)) \
  CASE(parsed<short>("257", 0, 257)) \
  CASE(parsed<int>("-71", 0, -71)) \
  CASE(parsed<unsigned>("153", 0, 153u)) \
  CASE(parsed<long long>("+832173431200014932166", 3, 0LL)) \
  CASE(parsed<unsigned char>("9x", 2, 0)) \
  CASE(parsed<short>("2147483648", 3, 0)) \
  CASE(parsed<int>("482098", 0, 482098)) \
  CASE(parsed<unsigned>("9223372036854775805", 3, 0u)) \
  CASE(parsed<long long>("4294967295", 0, 4294967295LL)) \
  CASE(parsed<unsigned char>("19", 0, 19)) \
  CASE(parsed<short>("4294967295", 3, 0)) \
  CASE(parsed<int>("9223372036854775810", 3, 0)) \
  CASE(parsed<unsigned>("26-817", 2, 0u)) \
  CASE(parsed<long long>("+216", 0, 216LL)) \
  CASE(parsed<unsigned char>("9223372036854775806", 3, 0)) \
  CASE(parsed<short>("5 7x-3", 2, 0)) \
  CASE(parsed<int>("3185x", 2, 0)) \
  CASE(parsed<unsigned>("4294967295", 0, 4294967295u)) \
  CASE(parsed<long long>("-174", 0, -174LL)) \
  CASE(parsed<unsigned char>("809709075854088786740", 3, 0)) \
  CASE(parsed<short>("245", 0, 245)) \
  CASE(parsed<int>("-4294967296", 3, 0)) \
  CASE(parsed<unsigned>("+16412", 0, 16412u)) \
  CASE(parsed<long long>("+4294967294", 0, 4294967294LL)) \
  CASE(parsed<unsigned char>("- 38-6", 2, 0)) \
  CASE(parsed<short>(" 362+", 2, 0)) \
  CASE(parsed<int>("4294967296", 3, 0)) \
  CASE(parsed<unsigned>("4294967297", 3, 0u)) \
  CASE(parsed<long long>("9", 0, 9LL)) \
  CASE(parsed<unsigned char>("181+", 2, 0)) \
  CASE(parsed<short>("8", 0, 8)) \
  CASE(parsed<int>("9223372036854775810", 3, 0)) \
  CASE(parsed<unsigned>(" 682-", 2, 0u)) \
  CASE(parsed<long long>("+64932", 0, 64932LL)) \
  CASE(parsed<unsigned char>("1-552", 2, 0)) \
  CASE(parsed<short>("-50366", 3, 0)) \
  CASE(parsed<int>("4294967294", 3, 0)) \
  CASE(parsed<unsigned>("+", 2, 0u)) \
  CASE(parsed<long long>(" +", 2, 0LL)) \
  CASE(parsed<unsigned char>("+54690", 3, 0)) \
  CASE(parsed<short>("43", 0, 43)) \
  CASE(parsed<int>("5-x2", 2, 0)) \
  CASE(parsed<unsigned>("64503", 0, 64503u)) \
  CASE(parsed<long long>("4", 0, 4LL)) \
  CASE(parsed<unsigned char>("9195 ", 2, 0)) \
  CASE(parsed<short>("4294967294", 3, 0)) \
  CASE(parsed<int>("-3", 0, -3)) \
  CASE(parsed<unsigned>("+27810", 0, 27810u)) \
  CASE(parsed<long long>("6+789", 2, 0LL)) \
  CASE(parsed<unsigned char>("4294967296", 3, 0)) \
  CASE(parsed<short>("24464", 0, 24464)) \
  CASE(parsed<int>("-4294967298", 3, 0)) \
  CASE(parsed<unsigned>("2147483649", 0, 2147483649u)) \
  CASE(parsed<long long>("  150", 2, 0LL)) \
  CASE(parsed<unsigned char>("2147483648", 3, 0)) \
  CASE(parsed<short>("62541", 3, 0)) \
  CASE(parsed<int>("-9223372036854775809", 3, 0)) \
  CASE(parsed<unsigned>("9223372036854775805", 3, 0u)) \
  CASE(parsed<long long>("02553", 0, 2553LL)) \
  CASE(parsed<unsigned char>("9223372036854775808", 3, 0)) \
  CASE(parsed<short>("126", 0, 126)) \
  CASE(parsed<int>("-2147483645", 0, -2147483645)) \
  CASE(parsed<unsigned>("207x5", 2, 0u)) \
  CASE(parsed<long long>("0", 0, 0LL)) \
  CASE(parsed<unsigned char>("-280", 2, 0)) \
  CASE(parsed<short>("++x862", 2, 0)) \
  CASE(parsed<int>("31", 0, 31)) \
  CASE(parsed<unsigned>("9223372036854775807", 3, 0u)) \
  CASE(parsed<long long>("+0", 0, 0LL)) \
  CASE(parsed<unsigned char>("+9223372036854775805", 3, 0)) \
  CASE(parsed<short>("+9223372036854775807", 3, 0)) \
  CASE(parsed<int>("-297", 0, -297)) \
  CASE(parsed<unsigned>("+9x6x", 2, 0u)) \
  CASE(parsed<long long>("51+", 2, 0LL)) \
  CASE(parsed<unsigned char>("+9223372036854775810", 3, 0)) \
  CASE(parsed<short>("-2147483649", 3, 0)) \
  CASE(parsed<int>("791835782417689024406", 3, 0)) \
  CASE(parsed<unsigned>("6x", 2, 0u)) \
  CASE(parsed<long long>("182", 0, 182LL)) \
  CASE(parsed<unsigned char>("-27336", 2, 0)) \
  CASE(parsed<short>("695", 0, 695)) \
  CASE(parsed<int>("47944", 0, 47944)) \
  CASE(parsed<unsigned>("31556", 0, 31556u)) \
  CASE(parsed<long long>("4--50-", 2, 0LL)) \
  CASE(parsed<unsigned char>("772", 3, 0)) \
  CASE(parsed<short>("5", 0, 5)) \
  CASE(parsed<int>("-9223372036854775805", 3, 0)) \
  CASE(parsed<unsigned>("0x4 ", 2, 0u)) \
  CASE(parsed<long long>("+4294967297", 0, 4294967297LL)) \
  CASE(parsed<unsigned char>("2147483649", 3, 0)) \
  CASE(parsed<short>("3", 0, 3)) \
  CASE(parsed<int>("2147483645", 0, 2147483645)) \
  CASE(parsed<unsigned>("08373", 0, 8373u)) \
  CASE(parsed<long long>("-2147483646", 0, -2147483646LL)) \
  CASE(parsed<unsigned char>("24254", 3, 0)) \
  CASE(parsed<short>("41138", 3, 0)) \
  CASE(parsed<int>("-549592277283873372834", 3, 0)) \
  CASE(parsed<unsigned>("2147483650", 0, 2147483650u)) \
  CASE(parsed<long long>("6x3-0", 2, 0LL)) \
  CASE(parsed<unsigned char>("55", 0, 55)) \
  CASE(parsed<short>("+4294967294", 3, 0)) \
  CASE(parsed<int>("45 x5", 2, 0)) \
  CASE(parsed<unsigned>("-2147483648", 2, 0u)) \
  CASE(parsed<long long>("19594", 0, 19594LL)) \
  CASE(parsed<unsigned char>("-2147483650", 2, 0)) \
  CASE(parsed<short>("153400221844427796521", 3, 0)) \
  CASE(parsed<int>("9223372036854775810", 3, 0)) \
  CASE(parsed<unsigned>("55+126", 2, 0u)) \
  CASE(parsed<long long>("-2147483646", 0, -2147483646LL)) \
  CASE(parsed<unsigned char>("4-", 2, 0)) \
  CASE(parsed<short>("17754", 0, 17754)) \

PARSE(IN_A_CONSTANT_EXPRESSION)
static int run_parse() {
  int failed = 0;
  PARSE(WHEN_RUN)
  return failed;
}

#define SORT(CASE) \
  CASE(sorts<1>({1}, {1})) \
  CASE(sorts<2>({2, 1}, {1, 2})) \
  CASE(sorts<2>({1, 1}, {1, 1})) \
  CASE(sorts<3>({3, 1, 2}, {1, 2, 3})) \
  CASE(sorts<3>({1, 2, 3}, {1, 2, 3})) \
  CASE(sorts<3>({3, 2, 1}, {1, 2, 3})) \
  CASE(sorts<4>({0, 0, 0, 0}, {0, 0, 0, 0})) \
  CASE(sorts<3>({2147483647, (-2147483647 - 1), 0}, {(-2147483647 - 1), 0, 2147483647})) \
  CASE(sorts<5>({5, 5, 1, 5, 1}, {1, 1, 5, 5, 5})) \
  CASE(sorts<5>({2147483647, 2147483647, (-2147483647 - 1), -3, -580}, {(-2147483647 - 1), -580, -3, 2147483647, 2147483647})) \
  CASE(sorts<14>({-727, 2147483647, 2, -832, 2147483647, (-2147483647 - 1), -4, 2147483647, 8, (-2147483647 - 1), -5, (-2147483647 - 1), 1, 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -832, -727, -5, -4, 1, 2, 8, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<3>({(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1)})) \
  CASE(sorts<6>({2147483647, 4, (-2147483647 - 1), 2147483647, 898, 2147483647}, {(-2147483647 - 1), 4, 898, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<11>({(-2147483647 - 1), -340, 2147483647, 69, -80, 988, 495, -7, 2147483647, (-2147483647 - 1), 628}, {(-2147483647 - 1), (-2147483647 - 1), -340, -80, -7, 69, 495, 628, 988, 2147483647, 2147483647})) \
  CASE(sorts<11>({6, 2147483647, (-2147483647 - 1), (-2147483647 - 1), -104, 8, (-2147483647 - 1), -670, 5, (-2147483647 - 1), 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -670, -104, 5, 6, 8, 2147483647, 2147483647})) \
  CASE(sorts<9>({179, -91, 2147483647, (-2147483647 - 1), -717, -731, -369, 2147483647, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), -731, -717, -369, -91, 179, 2147483647, 2147483647})) \
  CASE(sorts<4>({(-2147483647 - 1), 725, 379, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), 379, 725})) \
  CASE(sorts<3>({-222, 2147483647, 710}, {-222, 710, 2147483647})) \
  CASE(sorts<2>({-7, 2147483647}, {-7, 2147483647})) \
  CASE(sorts<4>({-187, 6, 2147483647, (-2147483647 - 1)}, {(-2147483647 - 1), -187, 6, 2147483647})) \
  CASE(sorts<7>({(-2147483647 - 1), -4, 8, 2147483647, (-2147483647 - 1), -6, 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), -6, -4, 8, 2147483647, 2147483647})) \
  CASE(sorts<9>({1, 2147483647, 35, (-2147483647 - 1), 251, 611, 330, -6, 2147483647}, {(-2147483647 - 1), -6, 1, 35, 251, 330, 611, 2147483647, 2147483647})) \
  CASE(sorts<4>({(-2147483647 - 1), -1, 2147483647, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), -1, 2147483647})) \
  CASE(sorts<12>({(-2147483647 - 1), 0, 2147483647, -5, (-2147483647 - 1), 2147483647, (-2147483647 - 1), 2147483647, 2147483647, 858, -507, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -507, -5, 0, 858, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<11>({2147483647, (-2147483647 - 1), 2147483647, (-2147483647 - 1), 2147483647, 371, (-2147483647 - 1), -2, -213, 2147483647, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -213, -2, 371, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<3>({949, 92, 2147483647}, {92, 949, 2147483647})) \
  CASE(sorts<8>({(-2147483647 - 1), -603, 986, 2147483647, 69, (-2147483647 - 1), 217, -266}, {(-2147483647 - 1), (-2147483647 - 1), -603, -266, 69, 217, 986, 2147483647})) \
  CASE(sorts<5>({2147483647, 9, 2147483647, -708, 451}, {-708, 9, 451, 2147483647, 2147483647})) \
  CASE(sorts<6>({2147483647, 2147483647, 472, -3, (-2147483647 - 1), 7}, {(-2147483647 - 1), -3, 7, 472, 2147483647, 2147483647})) \
  CASE(sorts<14>({-6, 3, 2147483647, 2147483647, (-2147483647 - 1), 2147483647, 977, -867, -2, 2147483647, 2147483647, 9, -4, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), -867, -6, -4, -2, 3, 9, 977, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<8>({760, 2147483647, 1, -70, 7, -760, -106, -252}, {-760, -252, -106, -70, 1, 7, 760, 2147483647})) \
  CASE(sorts<4>({2147483647, -9, 9, 6}, {-9, 6, 9, 2147483647})) \
  CASE(sorts<4>({2147483647, 2147483647, 2147483647, (-2147483647 - 1)}, {(-2147483647 - 1), 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<9>({-863, (-2147483647 - 1), (-2147483647 - 1), 808, -6, 2147483647, (-2147483647 - 1), 6, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -863, -6, 6, 808, 2147483647})) \
  CASE(sorts<8>({-8, 2147483647, (-2147483647 - 1), 2147483647, 5, 52, (-2147483647 - 1), 208}, {(-2147483647 - 1), (-2147483647 - 1), -8, 5, 52, 208, 2147483647, 2147483647})) \
  CASE(sorts<7>({2147483647, 2147483647, 540, 0, -5, (-2147483647 - 1), (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), -5, 0, 540, 2147483647, 2147483647})) \
  CASE(sorts<4>({27, 5, (-2147483647 - 1), -240}, {(-2147483647 - 1), -240, 5, 27})) \
  CASE(sorts<13>({101, -1, 5, -1, 9, (-2147483647 - 1), 2147483647, 2147483647, 7, -3, -6, (-2147483647 - 1), -669}, {(-2147483647 - 1), (-2147483647 - 1), -669, -6, -3, -1, -1, 5, 7, 9, 101, 2147483647, 2147483647})) \
  CASE(sorts<5>({(-2147483647 - 1), (-2147483647 - 1), -415, (-2147483647 - 1), -8}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -415, -8})) \
  CASE(sorts<8>({2147483647, 4, -4, 2147483647, (-2147483647 - 1), 865, 616, -2}, {(-2147483647 - 1), -4, -2, 4, 616, 865, 2147483647, 2147483647})) \
  CASE(sorts<7>({2147483647, 667, -473, 7, 6, (-2147483647 - 1), 839}, {(-2147483647 - 1), -473, 6, 7, 667, 839, 2147483647})) \
  CASE(sorts<14>({2147483647, 2147483647, 5, 2147483647, (-2147483647 - 1), (-2147483647 - 1), -491, 6, (-2147483647 - 1), 2147483647, 2147483647, -129, 2147483647, 4}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -491, -129, 4, 5, 6, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<5>({2147483647, -1, 602, (-2147483647 - 1), -9}, {(-2147483647 - 1), -9, -1, 602, 2147483647})) \
  CASE(sorts<14>({(-2147483647 - 1), -419, 2147483647, -20, 2147483647, 641, 2147483647, -8, -2, (-2147483647 - 1), -8, -7, (-2147483647 - 1), 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -419, -20, -8, -8, -7, -2, 641, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<11>({(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -492, (-2147483647 - 1), (-2147483647 - 1), 2147483647, 788, 991, (-2147483647 - 1), -586}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -586, -492, 788, 991, 2147483647})) \
  CASE(sorts<4>({8, -210, 2147483647, -3}, {-210, -3, 8, 2147483647})) \
  CASE(sorts<13>({580, 2147483647, 1, 686, 2147483647, 8, 2147483647, -776, (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -1, -9}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -776, -9, -1, 1, 8, 580, 686, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<12>({-914, 2147483647, -766, -6, 303, -9, 2147483647, -4, -2, 784, 1, (-2147483647 - 1)}, {(-2147483647 - 1), -914, -766, -9, -6, -4, -2, 1, 303, 784, 2147483647, 2147483647})) \
  CASE(sorts<5>({(-2147483647 - 1), 2147483647, 2147483647, -819, 2147483647}, {(-2147483647 - 1), -819, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<4>({-3, (-2147483647 - 1), (-2147483647 - 1), 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), -3, 2147483647})) \
  CASE(sorts<13>({9, 2147483647, (-2147483647 - 1), -910, 2147483647, 0, -454, 66, -820, 6, (-2147483647 - 1), -9, 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), -910, -820, -454, -9, 0, 6, 9, 66, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<9>({928, 9, 787, (-2147483647 - 1), 2147483647, (-2147483647 - 1), 673, 2147483647, -209}, {(-2147483647 - 1), (-2147483647 - 1), -209, 9, 673, 787, 928, 2147483647, 2147483647})) \
  CASE(sorts<8>({(-2147483647 - 1), 2147483647, 9, 5, (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), 171}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), 5, 9, 171, 2147483647})) \
  CASE(sorts<8>({2147483647, 2147483647, (-2147483647 - 1), (-2147483647 - 1), -9, 280, -2, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -9, -2, 280, 2147483647, 2147483647})) \
  CASE(sorts<8>({2147483647, 2147483647, 9, (-2147483647 - 1), (-2147483647 - 1), 2147483647, 2147483647, -514}, {(-2147483647 - 1), (-2147483647 - 1), -514, 9, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<7>({2147483647, 2147483647, -633, -7, -4, 102, 2147483647}, {-633, -7, -4, 102, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<5>({2147483647, -3, 2147483647, (-2147483647 - 1), 5}, {(-2147483647 - 1), -3, 5, 2147483647, 2147483647})) \
  CASE(sorts<3>({2147483647, 2147483647, 710}, {710, 2147483647, 2147483647})) \
  CASE(sorts<6>({2147483647, (-2147483647 - 1), 2147483647, (-2147483647 - 1), -266, -1}, {(-2147483647 - 1), (-2147483647 - 1), -266, -1, 2147483647, 2147483647})) \
  CASE(sorts<6>({(-2147483647 - 1), 2147483647, 2147483647, -551, -6, -4}, {(-2147483647 - 1), -551, -6, -4, 2147483647, 2147483647})) \
  CASE(sorts<9>({2147483647, (-2147483647 - 1), 2147483647, 2147483647, (-2147483647 - 1), 2147483647, -831, (-2147483647 - 1), 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -831, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<11>({-618, (-2147483647 - 1), (-2147483647 - 1), 848, -5, 2147483647, -266, -388, 2147483647, (-2147483647 - 1), -8}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -618, -388, -266, -8, -5, 848, 2147483647, 2147483647})) \
  CASE(sorts<2>({-491, 2147483647}, {-491, 2147483647})) \
  CASE(sorts<9>({(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -7, 2147483647, -4, -951, 2147483647, (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -951, -7, -4, 2147483647, 2147483647})) \
  CASE(sorts<13>({2147483647, 2147483647, 5, 1, 3, 0, 5, 2147483647, 2147483647, 2147483647, -6, 2147483647, 2147483647}, {-6, 0, 1, 3, 5, 5, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<13>({(-2147483647 - 1), 2147483647, 2147483647, (-2147483647 - 1), 2147483647, 2147483647, -337, -195, 7, 2147483647, 2147483647, (-2147483647 - 1), (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), (-2147483647 - 1), -337, -195, 7, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647, 2147483647})) \
  CASE(sorts<8>({(-2147483647 - 1), -9, -42, -507, -8, -6, -8, 2147483647}, {(-2147483647 - 1), -507, -42, -9, -8, -8, -6, 2147483647})) \
  CASE(sorts<4>({2, 996, 2147483647, 2147483647}, {2, 996, 2147483647, 2147483647})) \
  CASE(sorts<10>({368, 1, -8, 9, 5, (-2147483647 - 1), (-2147483647 - 1), 5, -374, 7}, {(-2147483647 - 1), (-2147483647 - 1), -374, -8, 1, 5, 5, 7, 9, 368})) \
  CASE(sorts<7>({2147483647, -5, -484, 888, 8, 2147483647, 313}, {-484, -5, 8, 313, 888, 2147483647, 2147483647})) \
  CASE(sorts<8>({2147483647, -6, (-2147483647 - 1), 1000, 712, (-2147483647 - 1), 7, 2147483647}, {(-2147483647 - 1), (-2147483647 - 1), -6, 7, 712, 1000, 2147483647, 2147483647})) \
  CASE(sorts<3>({(-2147483647 - 1), -6, -171}, {(-2147483647 - 1), -171, -6})) \
  CASE(sorts<3>({685, (-2147483647 - 1), (-2147483647 - 1)}, {(-2147483647 - 1), (-2147483647 - 1), 685})) \
  CASE(sorts<7>({160, (-2147483647 - 1), 6, -966, -469, (-2147483647 - 1), 541}, {(-2147483647 - 1), (-2147483647 - 1), -966, -469, 6, 160, 541})) \

SORT(IN_A_CONSTANT_EXPRESSION)
static int run_sort() {
  int failed = 0;
  SORT(WHEN_RUN)
  return failed;
}

#define CHECKED(CASE) \
  CASE(checked_add(0, 0, true, 0)) \
  CASE(checked_sub(0, 1, true, -1)) \
  CASE(checked_mul(0, -1, true, 0)) \
  CASE(checked_add(0, 2, true, 2)) \
  CASE(checked_sub(0, -2, true, 2)) \
  CASE(checked_mul(0, 2147483647, true, 0)) \
  CASE(checked_add(0, (-2147483647 - 1), true, (-2147483647 - 1))) \
  CASE(checked_sub(0, 2147483646, true, -2147483646)) \
  CASE(checked_mul(0, -2147483647, true, 0)) \
  CASE(checked_add(1, 0, true, 1)) \
  CASE(checked_sub(1, 1, true, 0)) \
  CASE(checked_mul(1, -1, true, -1)) \
  CASE(checked_add(1, 2, true, 3)) \
  CASE(checked_sub(1, -2, true, 3)) \
  CASE(checked_mul(1, 2147483647, true, 2147483647)) \
  CASE(checked_add(1, (-2147483647 - 1), true, -2147483647)) \
  CASE(checked_sub(1, 2147483646, true, -2147483645)) \
  CASE(checked_mul(1, -2147483647, true, -2147483647)) \
  CASE(checked_add(-1, 0, true, -1)) \
  CASE(checked_sub(-1, 1, true, -2)) \
  CASE(checked_mul(-1, -1, true, 1)) \
  CASE(checked_add(-1, 2, true, 1)) \
  CASE(checked_sub(-1, -2, true, 1)) \
  CASE(checked_mul(-1, 2147483647, true, -2147483647)) \
  CASE(checked_add(-1, (-2147483647 - 1), false, 0)) \
  CASE(checked_sub(-1, 2147483646, true, -2147483647)) \
  CASE(checked_mul(-1, -2147483647, true, 2147483647)) \
  CASE(checked_add(2, 0, true, 2)) \
  CASE(checked_sub(2, 1, true, 1)) \
  CASE(checked_mul(2, -1, true, -2)) \
  CASE(checked_add(2, 2, true, 4)) \
  CASE(checked_sub(2, -2, true, 4)) \
  CASE(checked_mul(2, 2147483647, false, 0)) \
  CASE(checked_add(2, (-2147483647 - 1), true, -2147483646)) \
  CASE(checked_sub(2, 2147483646, true, -2147483644)) \
  CASE(checked_mul(2, -2147483647, false, 0)) \
  CASE(checked_add(-2, 0, true, -2)) \
  CASE(checked_sub(-2, 1, true, -3)) \
  CASE(checked_mul(-2, -1, true, 2)) \
  CASE(checked_add(-2, 2, true, 0)) \
  CASE(checked_sub(-2, -2, true, 0)) \
  CASE(checked_mul(-2, 2147483647, false, 0)) \
  CASE(checked_add(-2, (-2147483647 - 1), false, 0)) \
  CASE(checked_sub(-2, 2147483646, true, (-2147483647 - 1))) \
  CASE(checked_mul(-2, -2147483647, false, 0)) \
  CASE(checked_add(2147483647, 0, true, 2147483647)) \
  CASE(checked_sub(2147483647, 1, true, 2147483646)) \
  CASE(checked_mul(2147483647, -1, true, -2147483647)) \
  CASE(checked_add(2147483647, 2, false, 0)) \
  CASE(checked_sub(2147483647, -2, false, 0)) \
  CASE(checked_mul(2147483647, 2147483647, false, 0)) \
  CASE(checked_add(2147483647, (-2147483647 - 1), true, -1)) \
  CASE(checked_sub(2147483647, 2147483646, true, 1)) \
  CASE(checked_mul(2147483647, -2147483647, false, 0)) \
  CASE(checked_add((-2147483647 - 1), 0, true, (-2147483647 - 1))) \
  CASE(checked_sub((-2147483647 - 1), 1, false, 0)) \
  CASE(checked_mul((-2147483647 - 1), -1, false, 0)) \
  CASE(checked_add((-2147483647 - 1), 2, true, -2147483646)) \
  CASE(checked_sub((-2147483647 - 1), -2, true, -2147483646)) \
  CASE(checked_mul((-2147483647 - 1), 2147483647, false, 0)) \
  CASE(checked_add((-2147483647 - 1), (-2147483647 - 1), false, 0)) \
  CASE(checked_sub((-2147483647 - 1), 2147483646, false, 0)) \
  CASE(checked_mul((-2147483647 - 1), -2147483647, false, 0)) \
  CASE(checked_add(2147483646, 0, true, 2147483646)) \
  CASE(checked_sub(2147483646, 1, true, 2147483645)) \
  CASE(checked_mul(2147483646, -1, true, -2147483646)) \
  CASE(checked_add(2147483646, 2, false, 0)) \
  CASE(checked_sub(2147483646, -2, false, 0)) \
  CASE(checked_mul(2147483646, 2147483647, false, 0)) \
  CASE(checked_add(2147483646, (-2147483647 - 1), true, -2)) \
  CASE(checked_sub(2147483646, 2147483646, true, 0)) \
  CASE(checked_mul(2147483646, -2147483647, false, 0)) \
  CASE(checked_add(-2147483647, 0, true, -2147483647)) \
  CASE(checked_sub(-2147483647, 1, true, (-2147483647 - 1))) \
  CASE(checked_mul(-2147483647, -1, true, 2147483647)) \
  CASE(checked_add(-2147483647, 2, true, -2147483645)) \
  CASE(checked_sub(-2147483647, -2, true, -2147483645)) \
  CASE(checked_mul(-2147483647, 2147483647, false, 0)) \
  CASE(checked_add(-2147483647, (-2147483647 - 1), false, 0)) \
  CASE(checked_sub(-2147483647, 2147483646, false, 0)) \
  CASE(checked_mul(-2147483647, -2147483647, false, 0)) \
  CASE(checked_add(46341, 65536, true, 111877)) \
  CASE(checked_sub(-46341, -2147483647, true, 2147437306)) \
  CASE(checked_mul(-1, 2147483646, true, -2147483646)) \
  CASE(checked_add(-46340, 0, true, -46340)) \
  CASE(checked_sub(2147483646, -65536, false, 0)) \
  CASE(checked_mul(65536, 0, true, 0)) \
  CASE(checked_add(-2, (-2147483647 - 1), false, 0)) \
  CASE(checked_sub(1862267336, 65536, true, 1862201800)) \
  CASE(checked_mul(46340, 1, true, 46340)) \
  CASE(checked_add(46340, -2147483647, true, -2147437307)) \
  CASE(checked_sub(61379841, 65536, true, 61314305)) \
  CASE(checked_mul(-2147483647, 46340, false, 0)) \
  CASE(checked_add(46340, 2147483647, false, 0)) \
  CASE(checked_sub(46341, -2147483647, false, 0)) \
  CASE(checked_mul(744543622, 2147483647, false, 0)) \
  CASE(checked_add(-1, (-2147483647 - 1), false, 0)) \
  CASE(checked_sub(46340, 65536, true, -19196)) \
  CASE(checked_mul(46341, 0, true, 0)) \
  CASE(checked_add(-46340, 65536, true, 19196)) \
  CASE(checked_sub(46341, -65536, true, 111877)) \
  CASE(checked_mul(-2147483647, (-2147483647 - 1), false, 0)) \
  CASE(checked_add(2147483647, 1, false, 0)) \
  CASE(checked_sub(2, 46340, true, -46338)) \
  CASE(checked_mul(2147483646, 65536, false, 0)) \
  CASE(checked_add(-46341, 2147483647, true, 2147437306)) \
  CASE(checked_sub(-46341, -2147483647, true, 2147437306)) \
  CASE(checked_mul(46340, -2147483647, false, 0)) \
  CASE(checked_add(2147483647, -2147483647, true, 0)) \
  CASE(checked_sub(65536, 2, true, 65534)) \
  CASE(checked_mul(2147483647, (-2147483647 - 1), false, 0)) \
  CASE(checked_add(-46341, 0, true, -46341)) \
  CASE(checked_sub(-46341, 2, true, -46343)) \
  CASE(checked_mul((-2147483647 - 1), 2147483647, false, 0)) \
  CASE(checked_add(0, -46341, true, -46341)) \
  CASE(checked_sub(0, 65536, true, -65536)) \
  CASE(checked_mul(-46341, 65536, false, 0)) \
  CASE(checked_add(2147483646, -65536, true, 2147418110)) \
  CASE(checked_sub(-2147483647, 2147483646, false, 0)) \
  CASE(checked_mul(-2147483647, -2, false, 0)) \
  CASE(checked_add(-2147483647, 2147483646, true, -1)) \
  CASE(checked_sub(2, -2147483647, false, 0)) \
  CASE(checked_mul(2147483647, 1, true, 2147483647)) \
  CASE(checked_add(-46341, -2147483647, false, 0)) \
  CASE(checked_sub(1, -2, true, 3)) \
  CASE(checked_mul(65536, -46340, false, 0)) \
  CASE(checked_add((-2147483647 - 1), -2147483647, false, 0)) \
  CASE(checked_sub(-2, -46340, true, 46338)) \
  CASE(checked_mul(1, -2147483647, true, -2147483647)) \
  CASE(checked_add(-65536, 1, true, -65535)) \
  CASE(checked_sub(0, 80346, true, -80346)) \
  CASE(checked_mul(65536, -46340, false, 0)) \
  CASE(checked_add((-2147483647 - 1), 65536, true, -2147418112)) \
  CASE(checked_sub(46340, -1, true, 46341)) \
  CASE(checked_mul(-46341, 65536, false, 0)) \
  CASE(checked_add(2, -39919, true, -39917)) \
  CASE(checked_sub(-2, 2, true, -4)) \
  CASE(checked_mul(46341, -65536, false, 0)) \
  CASE(checked_add(-46341, 65360, true, 19019)) \
  CASE(checked_sub((-2147483647 - 1), 2147483646, false, 0)) \
  CASE(checked_mul(2, 0, true, 0)) \
  CASE(checked_add(46340, 1, true, 46341)) \
  CASE(checked_sub(-2, -1, true, -1)) \
  CASE(checked_mul(65536, -2, true, -131072)) \
  CASE(checked_add(65536, -46341, true, 19195)) \
  CASE(checked_sub(-1, 2147483646, true, -2147483647)) \
  CASE(checked_mul(-2, (-2147483647 - 1), false, 0)) \
  CASE(checked_add(-1, -2147483647, true, (-2147483647 - 1))) \
  CASE(checked_sub(65536, 2147483646, true, -2147418110)) \
  CASE(checked_mul(2, 65536, true, 131072)) \

CHECKED(IN_A_CONSTANT_EXPRESSION)
static int run_checked() {
  int failed = 0;
  CHECKED(WHEN_RUN)
  return failed;
}

int main() {
  return run_utf8() + run_utf16() + run_utf32() + run_parse() + run_sort() + run_checked();
}
