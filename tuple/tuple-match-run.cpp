// Runs aggregate patterns: tuples, nested tuples, aggregate classes,
// arrays, tuple payloads of choices, guards and bindings that alias the
// matched elements (including as an lvalue result).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 -g %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

extern "C" void abort();
static void check(bool OK) {
  if (!OK)
    abort();
}

static int func((int, int) tup) {
  const int c = 5;
  return match(tup) {
    [4    , y]           => 200 + y;
    [(c)  , y]           => 300 + y;
    [x @ 2, y]           => 300 + x + y;
    [x    , y] if(x > y) => 400 + x + y;
    [x    , y]           => 500 + x + y;
  };
}

struct Point { int x; int y; };

choice Shape {
  circle(double),
  rect(int, int),
  tri(int, int, int),
  empty,
};

static int area(Shape s) {
  return match(s) {
    .circle(_) => -1;
    .rect([w, h]) => w * h;
    .tri([a, b, _]) => a * b / 2;
    .empty => 0;
  };
}

static int classify(((int, char), Point) t) {
  return match(t) {
    [[0, 'a'], [x, _]] => x;
    [[n, _], [0, y]] => n + y;
    [[n, c], p] => n + c + p.x + p.y;
  };
}

static int &second_of((int, int) &t) {
  return match(mut t) -> int & { [_, y] => mut y; };
}

int main() {
  check(func((4, 1)) == 201);
  check(func((5, 1)) == 301);
  check(func((2, 1)) == 303);
  check(func((9, 1)) == 410);
  check(func((1, 9)) == 510);

  check(area(.rect((3, 4))) == 12);
  check(area(.tri((4, 5, 6))) == 10);
  check(area(.circle(1.0)) == -1);
  check(area(Shape::empty()) == 0);

  check(classify(((0, 'a'), Point{7, 8})) == 7);
  check(classify(((2, 'b'), Point{0, 9})) == 11);
  check(classify(((1, '\x01'), Point{2, 3})) == 7);

  int arr[3] = {1, 2, 3};
  int sum = match(arr) { [a, b, c] => a + b + c; };
  check(sum == 6);

  // A binding names the element itself.
  (int, int) t = (1, 2);
  mut second_of(&t) = 20;
  check(t.1 == 20);
  return 0;
}
