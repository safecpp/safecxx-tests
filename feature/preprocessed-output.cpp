// #feature sets the features of the file it is in, but preprocessed output is
// one file. -E and -frewrite-includes keep the #feature lines, and switch the
// features where the text of a file with another setting begins and ends, so
// that compiling the output gives what compiling the source gives: here,
// exactly one error, from relocating the legacy class. Were the header's
// setting lost, OnClass or Legacy would be read with the wrong one, and 'safe'
// or 'int^' would not parse.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only -I %S/Inputs %s 2>&1 \
// RUN:   | FileCheck --check-prefixes=BUILD,BUILD-LOC %s
//
// RUN: %safecxx -std=c++20 -E -I %S/Inputs %s -o %t.ii
// RUN: FileCheck --check-prefix=E --input-file %t.ii %s
// RUN: not %safecxx -std=c++20 -fsyntax-only %t.ii 2>&1 \
// RUN:   | FileCheck --check-prefixes=BUILD,BUILD-LOC %s
//
// RUN: %safecxx -std=c++20 -E -P -I %S/Inputs %s -o %t-p.ii
// RUN: not %safecxx -std=c++20 -fsyntax-only %t-p.ii 2>&1 \
// RUN:   | FileCheck --check-prefix=BUILD %s
//
// RUN: mkdir -p %t.dir
// RUN: not %safecxx -std=c++20 -c -save-temps=obj -I %S/Inputs %s \
// RUN:   -o %t.dir/out.o 2>&1 | FileCheck --check-prefixes=BUILD,BUILD-LOC %s
//
// RUN: %safecxx -std=c++20 -E -frewrite-includes -I %S/Inputs %s -o %t-r.cpp
// RUN: FileCheck --check-prefix=R --input-file %t-r.cpp %s
// RUN: not %safecxx -std=c++20 -fsyntax-only %t-r.cpp 2>&1 \
// RUN:   | FileCheck --check-prefixes=BUILD,BUILD-LOC %s

// The header turns safety on; back here it is off again.
// E: {{^}}# 1 "{{.*}}pp-on.h" 1
// E-NEXT: {{^}}#feature on safety
// E: {{^}}#feature off safety
// E-NEXT: {{^}}# {{[0-9]+}} "{{.*}}preprocessed-output.cpp" 2
// E: {{^}}int safe = 0;
// R: {{^}}# 1 "{{.*}}pp-on.h" 1
// R-NEXT: {{^}}#feature on safety
// R: {{^}}#feature off safety
// R-NEXT: {{^}}#endif /* {{.*}}pp-on.h expanded by -frewrite-includes */
#include "pp-on.h"

int safe = 0;

// E: {{^}}#feature on safety
// R: {{^}}#feature on safety
#feature on safety

// The header is read with safety off; back here it is on again.
// E: {{^}}#feature off safety
// E-NEXT: {{^}}# 1 "{{.*}}pp-legacy.h" 1
// E: {{^}}#feature on safety
// E-NEXT: {{^}}# {{[0-9]+}} "{{.*}}preprocessed-output.cpp" 2
// R: {{^}}#feature off safety
// R-NEXT: {{^}}# 1 "{{.*}}pp-legacy.h" 1
// R: {{^}}#feature on safety
// R-NEXT: {{^}}#endif /* {{.*}}pp-legacy.h expanded by -frewrite-includes */
#include "pp-legacy.h"

void borrow(int^ p) {}

void relocate() {
  OnClass a;
  OnClass b = rel a;
  Legacy l;
  // BUILD-LOC: preprocessed-output.cpp:[[@LINE+2]]:{{[0-9]+}}: error:
  // BUILD: cannot relocate an object of type 'Legacy': the class is defined without the safety feature
  Legacy m = rel l;
}

// BUILD-NOT: error:
// BUILD: 1 error generated
