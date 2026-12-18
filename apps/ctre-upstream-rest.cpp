// CTRE (apps/ctre, compile-time regular expressions) unchanged: its own
// tests are static assertions, so compiling them is running them. This part: the remaining small tests.
// The library leans on constant evaluation, class-type template arguments
// and deep template recursion, none of which Safe C++ may disturb in a file
// that does not turn the feature on.
// REQUIRES: safecxx, app-ctre
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/_bad_cycle.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/ci.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/cnttp.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/correct-conversion.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/gcc8.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/gets.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/is_prime.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/many-of-same-proto.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/mode.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/msvc.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/range.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/results.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/trampoline.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/../../apps/ctre/include %S/../../apps/ctre/tests/z_matching.cpp
