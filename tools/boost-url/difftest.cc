// Differential test of the parsing core of Boost.URL. It makes inputs from a
// fixed seed, runs each through the library and prints every result, one
// line a case. Built once against the original library and once against the
// Safe C++ port, the two outputs must be the same.
// Usage: difftest COUNT [SEED]

#include <boost/url/decode_view.hpp>
#include <boost/url/encode.hpp>
#include <boost/url/decode.hpp>
#include <boost/url/ipv4_address.hpp>
#include <boost/url/ipv6_address.hpp>
#include <boost/url/pct_string_view.hpp>
#include <boost/url/grammar/dec_octet_rule.hpp>
#include <boost/url/grammar/parse.hpp>
#include <boost/url/rfc/ipv4_address_rule.hpp>
#include <boost/url/rfc/ipv6_address_rule.hpp>
#include <boost/url/rfc/pchars.hpp>
#include <boost/url/rfc/unreserved_chars.hpp>
#include <boost/url/grammar/alnum_chars.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace urls = boost::urls;
namespace grammar = boost::urls::grammar;

static std::uint64_t state;
static unsigned rnd(unsigned n)
{
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return static_cast<unsigned>((state >> 33) % n);
}

static std::string hex(boost::core::string_view s)
{
    static const char* d = "0123456789abcdef";
    std::string r;
    for(unsigned char c : s) { r += d[c >> 4]; r += d[c & 15]; }
    return r;
}

static const char* const seeds[] = {
    "1.2.3.4", "255.255.255.255", "0.0.0.0", "01.2.3.4", "256.1.1.1",
    "::", "::1", "1::", "1:2:3:4:5:6:7:8", "::ffff:1.2.3.4", "1::2:3",
    "fe80::1:2:3:4", "1:2:3:4:5:6:1.2.3.4", "::1.2.3.4", "2001:db8::",
    "a%20b", "%41%42%43", "100%", "%4", "%zz", "a+b+c", "%2f%2F", "",
    "hello world", "%00%ff", "x%25y", "+%2B+", "%", "%%%", "abc%41",
};
static const char alphabet[] = "0123456789abcdefABCDEFxz:.%+ /~-";

static std::string make_input()
{
    std::string s = seeds[rnd(sizeof(seeds) / sizeof(seeds[0]))];
    unsigned edits = rnd(5);
    while(edits--)
    {
        char c = alphabet[rnd(sizeof(alphabet) - 1)];
        if(rnd(16) == 0) c = static_cast<char>(rnd(256));
        switch(rnd(3))
        {
        case 0: s.insert(s.begin() + rnd(s.size() + 1), c); break;
        case 1: if(! s.empty()) s.erase(s.begin() + rnd(s.size())); break;
        default: if(! s.empty()) s[rnd(s.size())] = c; break;
        }
    }
    return s;
}

template<class Rule>
static void rule(const char* name, std::string const& s, Rule const& r)
{
    char const* it = s.data();
    char const* const end = it + s.size();
    auto rv = grammar::parse(it, end, r);
    std::printf(" %s=%d/%d@%d", name, rv ? 0 : rv.error().value(),
        rv ? 0 : static_cast<int>(rv.error().category() ==
            boost::system::error_code(grammar::error::invalid).category()),
        static_cast<int>(it - s.data()));
}

int main(int argc, char** argv)
{
    long count = argc > 1 ? std::atol(argv[1]) : 1000;
    state = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
    for(long i = 0; i < count; ++i)
    {
        std::string const s = make_input();
        std::string const t = make_input();
        std::printf("%s", hex(s).c_str());

        rule("oct", s, grammar::dec_octet_rule);
        rule("r4", s, urls::ipv4_address_rule);
        rule("r6", s, urls::ipv6_address_rule);

        auto v4 = urls::parse_ipv4_address(s);
        if(v4)
            std::printf(" v4=%s/%lu", v4->to_string().c_str(),
                static_cast<unsigned long>(v4->to_uint()));
        else
            std::printf(" v4!%d", v4.error().value());
        auto v6 = urls::parse_ipv6_address(s);
        if(v6)
        {
            char buf[urls::ipv6_address::max_str_len];
            auto text = v6->to_buffer(buf, sizeof(buf));
            auto b = v6->to_bytes();
            std::printf(" v6=%.*s/%s/%d", static_cast<int>(text.size()),
                text.data(), hex({reinterpret_cast<char const*>(b.data()),
                    b.size()}).c_str(), static_cast<int>(v6->is_v4_mapped()));
            // The text of an address parses back to the same address.
            auto again = urls::parse_ipv6_address(text);
            std::printf("/%d", static_cast<int>(again && *again == *v6));
        }
        else
            std::printf(" v6!%d", v6.error().value());

        auto pv = urls::make_pct_string_view(s);
        if(pv)
        {
            std::printf(" pct=%zu", pv->decoded_size());
            for(int plus = 0; plus < 2; ++plus)
            {
                urls::encoding_opts opt;
                opt.space_as_plus = plus != 0;
                std::string out = pv->decode(opt);
                std::printf("/%s", hex(out).c_str());
                // A buffer that is too small, and one that fits exactly.
                char small[4] = {'#', '#', '#', '#'};
                auto n = urls::decode(small, 3, s, opt);
                std::printf("/%zu:%s", n ? *n : 99, hex({small, 4}).c_str());

                urls::decode_view dv(*pv, opt);
                auto tv = urls::make_pct_string_view(t);
                std::printf("/%zu,%d,%d,%d,%d", dv.size(),
                    static_cast<int>(dv.starts_with(t)),
                    static_cast<int>(dv.ends_with(t)),
                    dv.compare(t),
                    tv ? dv.compare(urls::decode_view(*tv, opt)) : 9);
                char const ch = t.empty() ? 'a' : t[0];
                std::printf(",%d,%d",
                    static_cast<int>(dv.find(ch).base() - dv.begin().base()),
                    static_cast<int>(dv.rfind(ch).base() - dv.begin().base()));
                if(! dv.empty())
                {
                    std::size_t const k = rnd(static_cast<unsigned>(dv.size()) + 1);
                    urls::decode_view a = dv, b = dv;
                    a.remove_prefix(k);
                    b.remove_suffix(k);
                    std::string sa(a.begin(), a.end()), sb(b.begin(), b.end());
                    std::printf(",%s,%s", hex(sa).c_str(), hex(sb).c_str());
                }
            }
        }
        else
            std::printf(" pct!%d", pv.error().value());

        for(int k = 0; k < 4; ++k)
        {
            urls::encoding_opts opt;
            opt.space_as_plus = (k & 1) != 0;
            opt.lower_case = (k & 2) != 0;
            std::string e1 = urls::encode(s, urls::pchars, opt);
            std::string e2 = urls::encode(s, urls::unreserved_chars, opt);
            std::string e3 = urls::encode(s, grammar::alnum_chars, opt);
            char small[6] = {'#', '#', '#', '#', '#', '#'};
            std::size_t const n = urls::encode(small, 5, s, urls::pchars, opt);
            std::printf(" e%d=%s|%s|%s|%zu|%zu:%s", k, e1.c_str(), e2.c_str(),
                e3.c_str(), urls::encoded_size(s, urls::pchars, opt), n,
                hex({small, 6}).c_str());
        }
        std::printf("\n");
    }
    return 0;
}
