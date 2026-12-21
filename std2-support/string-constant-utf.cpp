// A string literal converts to std2::string_constant<C> only if its code
// units are well-formed UTF (UTF-8 for char and char8_t, UTF-16 for
// char16_t, UTF-32 for char32_t, and by size for wchar_t), because std2's
// string views promise well-formed text. The same literals stay valid for
// every other use.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

namespace std2 {
template<class CharT>
class string_constant {
  const [CharT; dyn]^/static _text;
  string_constant() = delete;

public:
  const [CharT; dyn]^/static text(self) noexcept safe { return self._text; }
};
} // namespace std2

void take(std2::string_constant<char>) safe;
void take8(std2::string_constant<char8_t>) safe;
void take16(std2::string_constant<char16_t>) safe;
void take32(std2::string_constant<char32_t>) safe;
void takew(std2::string_constant<wchar_t>) safe;

void valid() safe {
  take("");
  take("ascii");
  take("caf\u00e9 \u4e2d \U0001F600");
  take("a\0b");
  take("\xc3\xa9");                // é written as bytes
  take("\xf4\x8f\xbf\xbf");        // U+10FFFF
  take8(u8"\u00e9");
  take16(u"\U0001F600");           // a surrogate pair
  take16(u"\xd83d\xde00");         // the same pair as escapes
  take32(U"\U0010FFFF");
  takew(L"\u00e9 \U0001F600");
  std2::string_constant<char> c = "copy";
  (void)c;
}

void invalid() safe {
  take("\xff");                    // expected-error {{string literal converted to 'std2::string_constant<char>' is not well-formed UTF-8; use an array of 'unsigned char' for arbitrary bytes}}
  take("ok\x80");                  // expected-error {{not well-formed UTF-8}}
  take("\xc0\xaf");                // expected-error {{not well-formed UTF-8}}
  take("\xe0\x80\xaf");            // expected-error {{not well-formed UTF-8}}
  take("\xed\xa0\x80");            // expected-error {{not well-formed UTF-8}}
  take("\xf4\x90\x80\x80");        // expected-error {{not well-formed UTF-8}}
  take("\xe2\x82");                // expected-error {{not well-formed UTF-8}}
  take("ab" "\xff");               // expected-error {{not well-formed UTF-8}}
  take8(u8"\xff");                 // expected-error {{string literal converted to 'std2::string_constant<char8_t>' is not well-formed UTF-8}}
  take16(u"\xd800");               // expected-error {{string literal converted to 'std2::string_constant<char16_t>' is not well-formed UTF-16}}
  take16(u"\xdc00x");              // expected-error {{not well-formed UTF-16}}
  take32(U"\xd800");               // expected-error {{string literal converted to 'std2::string_constant<char32_t>' is not well-formed UTF-32}}
  take32(U"\x110000");             // expected-error {{not well-formed UTF-32}}
  std2::string_constant<char> c = "\xfe"; // expected-error {{not well-formed UTF-8}}
}

// The error is on the code unit that breaks the text.
void location() safe {
  take("abc\xff");
  // expected-error@-1 {{not well-formed UTF-8}}
}

// Any bytes are still fine where no string_constant is made.
void bytes() safe {
  unsafe { const char* p = "\xff\xfe"; (void)p; }
  const char a[] = "\xff";
  (void)a;
}

#feature off safety

void legacy() {
  take("\xff");                    // expected-error {{not well-formed UTF-8}}
  const char* p = "\xff";
  (void)p;
}
