// The level-1 file builds with an upstream Clang, using a copy of
// safecxx_compat.h as a project that vendors it would.
// REQUIRES: system-clangxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: cp %compat_headers/safecxx_compat.h %t/
// RUN: %system_clangxx -std=c++20 -fsyntax-only -Wall -Wextra -Wpedantic -Werror -I %t %S/Inputs/level1.cpp
