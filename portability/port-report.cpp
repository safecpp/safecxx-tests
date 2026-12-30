// -fsafecxx-port-report=<file>: a JSON report of each function, type and
// mutable global in code with '#feature on safety', whether it can be ported
// to Rust, and its Rust signature (RUST_MAPPING.md).
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-port-report=%t/report.json %s
// RUN: FileCheck %s --input-file=%t/report.json
// The report doesn't turn on the warning.
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-port-report=%t/quiet.json %s 2>&1 | FileCheck %s --check-prefix=QUIET --allow-empty
// QUIET-NOT: warning:
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-port-report=%t/missing/report.json %s 2>&1 | FileCheck %s --check-prefix=OPEN
// OPEN: error: cannot open file '{{.*}}missing{{/|\\}}report.json'

// Outside the feature, nothing is reported.
void legacy(int& r);

#feature on safety
#include <std2.h>

struct Point { int x; int y; };

int dot(const Point^ a, const Point^ b) safe {
  return a->x * b->x + a->y * b->y;
}

auto first/(a)(const int^/a x, const int^ y) safe -> const int^/a { return x; }

template<typename T>
T id(T x) safe { return x; }

struct Counter {
  int n;
  void bump(self^) safe { self->n = self->n + 1; }
  int get(const self^) safe { return self->n; }
  static Counter make() safe { return Counter { 0 }; }
};

// An order of its own, which Rust's map takes from the key type.
struct by_size { bool operator()(const self^, const int^ a, const int^ b) safe; };
std2::vector<int> make_vec(std2::box<int> b, std2::optional<double> o, std2::map<int, std2::string> m, std2::unordered_set<int> s, std2::map<int, int, by_size> n) safe;

int over(int x) safe { return x; }
int over(double x) safe { return 1; }

int g_counter = 0;

choice Shape {
  circle(double),
  empty,
};

struct View/(a) {
  const int^/a item;
  std2::vector<int> rest;
};

template<typename T>
struct Wrap { T value; };

int uses_ref(int& r) { return r; }

int caller(const Point^ p) safe {
  return dot(p, p) + over(1);
}

// CHECK-NOT: "name": "legacy"
// CHECK:      "functions": [
// CHECK:        "name": "dot",
// CHECK-NEXT:   "location": "{{.*}}port-report.cpp:22:5",
// CHECK-NEXT:   "kind": "function",
// CHECK-NEXT:   "safe": true,
// CHECK-NEXT:   "defined": true,
// CHECK-NEXT:   "lines": 3,
// CHECK-NEXT:   "unsafe_blocks": 0,
// CHECK-NEXT:   "unsafe_lines": 0,
// CHECK-NEXT:   "portable": true,
// CHECK-NEXT:   "reasons": [],
// CHECK-NEXT:   "generics": [],
// CHECK-NEXT:   "lifetimes": [
// CHECK-NEXT:     "'l0",
// CHECK-NEXT:     "'l1"
// CHECK-NEXT:   ],
// CHECK-NEXT:   "where": [],
// CHECK-NEXT:   "receiver": null,
// CHECK-NEXT:   "params": [
// CHECK-NEXT:     {
// CHECK-NEXT:       "name": "a",
// CHECK-NEXT:       "type": "const Point ^",
// CHECK-NEXT:       "rust": "&'l0 Point",
// CHECK-NEXT:       "passing": "borrow"
// CHECK:            "rust": "&'l1 Point",
// CHECK:        "result": {
// CHECK-NEXT:     "type": "int",
// CHECK-NEXT:     "rust": "i32"
// CHECK-NEXT:   },
// CHECK-NEXT:   "calls": []

// A named lifetime keeps its name; the result shares it.
// CHECK:        "name": "first",
// CHECK:        "lifetimes": [
// CHECK-NEXT:     "'a",
// CHECK-NEXT:     "'l1"
// CHECK:          "rust": "&'a i32",
// CHECK:          "rust": "&'l1 i32",
// CHECK:        "result": {
// CHECK-NEXT:     "type": "const int ^/a",
// CHECK-NEXT:     "rust": "&'a i32"

// CHECK:        "name": "id",
// CHECK:        "generics": [
// CHECK-NEXT:     "T"
// CHECK:          "rust": "T",
// CHECK-NEXT:     "passing": "move"

// CHECK:        "name": "Counter::bump",
// CHECK-NEXT:   "location":
// CHECK-NEXT:   "kind": "method",
// CHECK-NEXT:   "class": "Counter",
// A borrowed receiver carries its lifetime, the first of the function's.
// CHECK:        "lifetimes": [
// CHECK-NEXT:     "'l0"
// CHECK:        "receiver": "&'l0 mut self",
// CHECK-NEXT:   "params": [],
// CHECK:        "name": "Counter::get",
// CHECK:        "receiver": "&'l0 self",
// CHECK:        "name": "Counter::make",
// CHECK-NEXT:   "location":
// CHECK-NEXT:   "kind": "associated_function",
// CHECK:        "receiver": null,

// std2 types map onto the Rust standard library.
// CHECK:        "name": "make_vec",
// CHECK:        "defined": false,
// CHECK:          "rust": "Box<i32>",
// CHECK-NEXT:     "passing": "move"
// CHECK:          "rust": "Option<f64>",
// CHECK:          "rust": "std::collections::BTreeMap<i32, String>",
// CHECK:          "rust": "std::collections::HashSet<i32>",
// CHECK:          "rust": "std2::map<i32, i32, by_size>",
// CHECK:          "rust": "Vec<i32>"

// CHECK:        "name": "over",
// CHECK-NEXT:   "location": "{{.*}}port-report.cpp:42:5",
// CHECK:        "portable": false,
// CHECK-NEXT:   "reasons": [
// CHECK-NEXT:     {
// CHECK-NEXT:       "kind": "overload",
// CHECK-NEXT:       "message": "an overloaded function",
// CHECK-NEXT:       "location": "{{.*}}port-report.cpp:42:5"
// CHECK:          "passing": "copy"
// CHECK:        "name": "over",
// CHECK-NEXT:   "location": "{{.*}}port-report.cpp:43:5",
// CHECK:          "rust": "f64",

// CHECK:        "name": "uses_ref",
// CHECK:        "safe": false,
// CHECK:        "portable": false,
// CHECK:            "kind": "reference",
// CHECK:          "rust": "&mut i32",
// CHECK-NEXT:     "passing": "reference"

// Direct callees, with their locations to tell overloads apart.
// CHECK:        "name": "caller",
// CHECK:        "calls": [
// CHECK-NEXT:     {
// CHECK-NEXT:       "name": "dot",
// CHECK-NEXT:       "location": "{{.*}}port-report.cpp:22:5"
// CHECK-NEXT:     },
// CHECK-NEXT:     {
// CHECK-NEXT:       "name": "over",
// CHECK-NEXT:       "location": "{{.*}}port-report.cpp:42:5"
// CHECK-NEXT:     }
// CHECK-NEXT:   ]

// CHECK:      "types": [
// CHECK:        "name": "Point",
// CHECK:        "kind": "struct",
// CHECK:        "copy": true,
// CHECK:        "fields": [
// CHECK-NEXT:     {
// CHECK-NEXT:       "name": "x",
// CHECK-NEXT:       "type": "int",
// CHECK-NEXT:       "rust": "i32"
// CHECK:        "name": "Counter",
// CHECK:        "name": "Shape",
// CHECK-NEXT:   "location":
// CHECK-NEXT:   "kind": "enum",
// CHECK:        "variants": [
// CHECK-NEXT:     {
// CHECK-NEXT:       "name": "circle",
// CHECK-NEXT:       "type": "double",
// CHECK-NEXT:       "rust": "f64"
// CHECK-NEXT:     },
// CHECK-NEXT:     {
// CHECK-NEXT:       "name": "empty",
// CHECK-NEXT:       "type": null,
// CHECK-NEXT:       "rust": null
// CHECK:        "name": "View",
// CHECK:        "lifetimes": [
// CHECK-NEXT:     "'a"
// CHECK:        "copy": false,
// CHECK:            "rust": "&'a i32"
// CHECK:            "rust": "Vec<i32>"
// CHECK:        "name": "Wrap",
// CHECK:        "generics": [
// CHECK-NEXT:     "T"

// CHECK:      "globals": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "name": "g_counter",
// CHECK-NEXT:     "location": "{{.*}}port-report.cpp:45:5",
// CHECK-NEXT:     "portable": false,
// CHECK-NEXT:     "reasons": [
// CHECK-NEXT:       {
// CHECK-NEXT:         "kind": "global_variable",
