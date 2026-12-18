// Declarations Circle 226 makes visible in every translation unit without an
// #include, which the upstream safe-cpp files rely on: size_t, ptrdiff_t,
// std::size_t, the exact-width integer types and the <limits.h> macros.
// Forced into each upstream test with -include by safecxx_upstream.py.
// The Safe C++ compiler itself declares none of these implicitly.
#include <cstddef>
#include <limits.h>
#include <stdint.h>
