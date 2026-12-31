// The snappy port (apps/snappy): its safe core compresses and decompresses
// through std2 slices, behind the legacy API. This runs snappy's own unit
// tests, built against the std2 the compiler ships, and checks that the
// whole core is safe.
// REQUIRES: safecxx, app-snappy
// RUN: rm -rf %t && mkdir -p %t
// RUN: sed -e 's/${HAVE_SYS_UIO_H_01}/1/' -e 's/${PROJECT_VERSION_[A-Z]*}/1/' %apps/snappy/snappy-stubs-public.h.in > %t/snappy-stubs-public.h
// RUN: %safecxx -std=c++20 -O1 -Wno-character-conversion -DHAVE_SYS_UIO_H=1 -DHAVE_SYS_MMAN_H=1 -DHAVE_FUNC_MMAP=1 -DHAVE_UNISTD_H=1 -DHAVE_SYS_RESOURCE_H=1 -DHAVE_SYS_TIME_H=1 -DHAVE_BUILTIN_CTZ=1 -DHAVE_BUILTIN_EXPECT=1 -I %t -I %apps/snappy -I %apps/snappy/third_party/googletest/googletest/include -I %apps/snappy/third_party/googletest/googletest %apps/snappy/snappy.cc %apps/snappy/snappy-core.cc %apps/snappy/snappy-c.cc %apps/snappy/snappy-sinksource.cc %apps/snappy/snappy-stubs-internal.cc %apps/snappy/snappy-test.cc %apps/snappy/snappy_test_data.cc %apps/snappy/snappy_unittest.cc %apps/snappy/third_party/googletest/googletest/src/gtest-all.cc %apps/snappy/third_party/googletest/googletest/src/gtest_main.cc -lstdc++ -lm -lpthread -o %t/unittest
// RUN: cd %apps/snappy && %t/unittest | FileCheck %s
// RUN: %safecxx -std=c++20 -Xclang -fsafecxx-port-report=%t/core.json -fsyntax-only -I %t -I %apps/snappy %apps/snappy/snappy-core.cc
// RUN: FileCheck --check-prefix=REPORT %s < %t/core.json

// CHECK: [  PASSED  ] 25 tests.

// REPORT: "name": "snappy::core::
// REPORT: "safe": true
// REPORT-NOT: "safe": false
// REPORT-NOT: "portable": false
