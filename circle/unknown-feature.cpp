// REQUIRES: circle
// RUN: not %circle -c %s -o %t.o 2>&1 | FileCheck %s

#feature on bogus_feature
// CHECK: bogus_feature is an unknown feature

int main() { return 0; }
