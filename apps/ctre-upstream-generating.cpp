// CTRE (apps/ctre, compile-time regular expressions) unchanged: its own
// tests are static assertions, so compiling them is running them. This part: the tests of the generated matchers.
// The library leans on constant evaluation, class-type template arguments
// and deep template recursion, none of which Safe C++ may disturb in a file
// that does not turn the feature on.
// REQUIRES: safecxx, app-ctre
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/generating.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/matching.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/matching3.cpp
