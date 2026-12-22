// The tinyxml2 port (apps/tinyxml2): its safe core keeps the document in an
// arena, behind the legacy node classes. This runs tinyxml2's own test, on a
// copy of its data because it writes files beside it, and checks that the
// whole core is safe.
// REQUIRES: safecxx, app-tinyxml2
// RUN: rm -rf %t && mkdir -p %t && cp -r %S/../../apps/tinyxml2/resources %t/
// RUN: %safecxx -std=c++20 -O1 -I %S/../../apps/tinyxml2 %S/../../apps/tinyxml2/tinyxml2.cpp %S/../../apps/tinyxml2/tinyxml2-core.cpp %S/../../apps/tinyxml2/xmltest.cpp -lstdc++ -lm -o %t/xmltest
// RUN: cd %t && ./xmltest | FileCheck %s
// RUN: %safecxx -std=c++20 -Xclang -fsafecxx-port-report=%t/core.json -fsyntax-only %S/../../apps/tinyxml2/tinyxml2-core.cpp
// RUN: FileCheck --check-prefix=REPORT %s < %t/core.json

// CHECK: Pass 528, Fail 0

// REPORT: "name": "tinyxml2::core::
// REPORT: "safe": true
// REPORT-NOT: "safe": false
// REPORT-NOT: "portable": false
