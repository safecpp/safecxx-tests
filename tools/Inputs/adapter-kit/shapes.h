// Declarations for the adapter kit test: the functions and types a C++
// module exports.
#pragma once
#feature on safety
#include <std2.h>

struct Point { int x; int y; };
struct Rect { Point min; Point max; };

struct Counter {
  int n;
  void inc(self^) safe;
  int get(const self^) safe;
};

// A class with a library member crosses only by reference.
struct Bag {
  std2::vector<int> items;
  int count(const self^) safe;
};

int dot(const Point^ a, const Point^ b) safe;
void bump(Point^ p) safe;
int area(Rect r) safe;
auto first/(a)(const int^/a x, const int^ y) safe -> const int^/a;
int sum(const [int; dyn]^ s) safe;
void fill(int v, [int; dyn]^ s) safe;
unsigned checksum(const [unsigned char; dyn]^ bytes) safe;
void xor_bytes(unsigned char key, [unsigned char; dyn]^ s) safe;
void divmod(int a, int b, int^ quotient) safe;
double scale(double x, float by) safe;
int bag_total(const Bag^ bag) safe;

// Owned library values cross as copies of their contents.
std2::vector<int> squares(int n) safe;
std2::vector<unsigned char> ramp(int n) safe;
int total(std2::vector<int> v) safe;
int total_ref(const std2::vector<int>^ v) safe;
std2::vector<Point> corners(Rect r) safe;
std2::string greet(std2::string_view name) safe;
int length(std2::string s) safe;
std2::box<Point> boxed(int x) safe;
int unbox(std2::box<Point> b) safe;
std2::optional<int> half(int x) safe;
int or_zero(std2::optional<Point> p) safe;

// Deep values (choices, results, vectors of owned values, mutable vectors)
// cross as a binary encoding.
choice Shape { empty, circle(int), rect(Rect) };
int shape_area(Shape s) safe;
std2::expected<int, std2::string> digit(int c) safe;
void append_squares(int n, std2::vector<int>^ v) safe;
std2::vector<std2::string> words() safe;

// Scratch space (--scratch Scratch): count_distinct resets it before
// reading, so it isn't passed across the boundary.
struct Scratch { std2::vector<int> slots; };
int count_distinct(const [int; dyn]^ s, Scratch^ scratch) safe;
