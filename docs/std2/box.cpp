// The examples of spec/std2-guide/box.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: box
void make_box() safe {
  box<string> a(string("text"));
  box<string> b = cpy a;  // a second string in a second allocation
  mut b->append("!");
  assert(*a == "text" && *b == "text!");
}

// example: box recursive setup
struct node {
  int value;
  unique_ptr<node> next;  // a node can't hold a node, but it can own one
};

// example: box recursive
void recursive_box() safe {
  node second{2, unique_ptr<node>(.none)};
  node first{1, unique_ptr<node>(.some(box<node>(rel second)))};
  assert(first.value == 1 && first.next.is_some());
}

// example: box from a pointer
void box_from_pointer() safe {
  unsafe {
    int* p = new int(7);
    box<int> b(p);  // b now owns *p and will delete it
  }
  assert(*b == 7);
}

// example: make_default
void make_default() safe {
  auto b = box<int>::make_default();
  assert(*b == 0);
}

// example: try_new
void try_new() safe {
  match (box<string>::try_new(string("text"))) {
    .ok(b)  => assert(*b == "text");
    .err(s) => assert(s == "text");  // no memory: the string is back
  };
}

// example: try_clone
void try_clone() safe {
  box<int> b(1);
  match (b.try_clone()) {
    .some(copy) => assert(*copy == 1);
    .none       => assert(*b == 1);  // no memory: b is untouched
  };
}

// example: borrow
void borrow() safe {
  box<int> b(1);
  int^ value = mut b.borrow();
  *value = 2;
  assert(*b.borrow() == 2);
}

// example: operator*
void deref() safe {
  box<int> b(1);
  *mut b += 1;
  assert(*b == 2);
}

// example: operator-> setup
struct point {
  int x;
  int y;
};

// example: operator->
void arrow() safe {
  box<point> p(point{1, 2});
  mut p->x = 10;
  assert(p->x == 10 && p->y == 2);
}

// example: get
void get_address() safe {
  box<int> b(5);
  int* p = b.get();
  unsafe { assert(*p == 5); }  // b still owns the value
}

// example: into_inner
void into_inner() safe {
  box<string> b(string("text"));
  string s = (rel b).into_inner();  // 'b' can't be used after this
  assert(s == "text");
}

// example: leak
void leak() safe {
  box<int> b(5);
  int* p = (rel b).leak();
  unsafe { box<int> again(p); }  // owned again, so it is freed
  assert(*again == 5);
}

// example: box of a base setup
struct shape {
  virtual int area() const safe = 0;
  virtual ~shape() safe {}
};

struct square final : shape {
  int side;
  explicit square(int s) safe : side(s) {}
  int area() const safe override { return side * side; }
};

struct strip final : shape {
  int length;
  explicit strip(int n) safe : length(n) {}
  int area() const safe override { return length; }
};

// example: box of a base
void box_of_base() safe {
  vector<box<shape>> shapes;
  mut shapes.push_back(box<square>(square(3)));  // converts from box<square>
  mut shapes.push_back(box<shape>(strip(5)));    // made from the value
  int total = 0;
  for (const box<shape>^ s : shapes)
    total += (*s)->area();
  assert(total == 14);
}

// example: box of an interface setup
interface speaker {
  string speak(const self^) safe;
};

struct dog {};
impl dog : speaker {
  string speak(const self^) safe override { return string("woof"); }
};

struct parrot { string word; };
impl parrot : speaker {
  string speak(const self^) safe override { return cpy self->word; }
};

// example: box of an interface
void box_of_interface() safe {
  vector<box<dyn speaker>> pets;
  mut pets.push_back(box<dog>(dog{}));
  mut pets.push_back(box<dyn speaker>(parrot{string("hello")}));
  assert(pets[0]->speak() == "woof");
  assert(pets[1]->speak() == "hello");
}

// example: interfaces
void box_interfaces() safe {
  box<int> a(1);
  box<int> b(2);
  assert(compare(^const a, ^const b) == ordering::less);
  assert(display_string(^const a) == "1");
  box<int> c = into<box<int>>(3);
  assert(*c == 3);
}

// example: unique_ptr
void make_unique_ptr() safe {
  unique_ptr<int> p = .none;
  assert(p.is_none());
  p = .some(box<int>(5));
  box<int> b = (mut p.take()).or_panic();
  assert(*b == 5 && p.is_none());
}
// end

int main() {
  make_box(); recursive_box(); box_from_pointer(); make_default(); try_new(); try_clone(); borrow();
  deref(); arrow(); get_address(); into_inner(); leak(); box_of_base();
  box_of_interface(); box_interfaces(); make_unique_ptr();
}
