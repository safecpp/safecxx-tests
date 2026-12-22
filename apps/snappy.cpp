// The snappy port (apps/snappy): its safe core compresses and decompresses
// through std2 slices, behind the legacy API. This runs snappy's own unit
// tests, built against the std2 the compiler ships, and checks that the
// whole core is safe.
// REQUIRES: safecxx, app-snappy
// RUN: rm -rf %t && mkdir -p %t
// RUN: sed -e 's/${HAVE_SYS_UIO_H_01}/1/' -e 's/${PROJECT_VERSION_[A-Z]*}/1/' %S/../../apps/snappy/snappy-stubs-public.h.in > %t/snappy-stubs-public.h
// RUN: %safecxx -std=c++20 -O1 -DNDEBUG -Wno-character-conversion -DHAVE_SYS_UIO_H=1 -DHAVE_SYS_MMAN_H=1 -DHAVE_FUNC_MMAP=1 -DHAVE_UNISTD_H=1 -DHAVE_SYS_RESOURCE_H=1 -DHAVE_SYS_TIME_H=1 -DHAVE_BUILTIN_CTZ=1 -DHAVE_BUILTIN_EXPECT=1 -I %t -I %S/../../apps/snappy -I %S/../../apps/snappy/third_party/googletest/googletest/include -I %S/../../apps/snappy/third_party/googletest/googletest %S/../../apps/snappy/snappy.cc %S/../../apps/snappy/snappy-core.cc %S/../../apps/snappy/snappy-c.cc %S/../../apps/snappy/snappy-sinksource.cc %S/../../apps/snappy/snappy-stubs-internal.cc %S/../../apps/snappy/snappy-test.cc %S/../../apps/snappy/snappy_test_data.cc %S/../../apps/snappy/snappy_unittest.cc %S/../../apps/snappy/third_party/googletest/googletest/src/gtest-all.cc %S/../../apps/snappy/third_party/googletest/googletest/src/gtest_main.cc -lstdc++ -lm -lpthread -o %t/unittest
// RUN: cd %S/../../apps/snappy && %t/unittest | FileCheck %s
// RUN: %safecxx -std=c++20 -Xclang -fsafecxx-port-report=%t/core.json -fsyntax-only -I %t -I %S/../../apps/snappy %S/../../apps/snappy/snappy-core.cc
// RUN: FileCheck --check-prefix=REPORT %s < %t/core.json

// CHECK: [  PASSED  ] 25 tests.

// REPORT: "name": "snappy::core::
// REPORT: "safe": true
// REPORT-NOT: "safe": false
// REPORT-NOT: "portable": false
