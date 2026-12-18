// Two-phase borrows: the mutable borrow made for a `self^` object argument
// is reserved first and activated at the call, so the other arguments may
// read the object. Anything that writes or mutably borrows it in between,
// or a borrow still in use at the call, is rejected.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-dump-mir %s \
// RUN:   2>/dev/null | FileCheck %s

#feature on safety

struct V {
  int x;
  void set(self^, int v) safe { self->x = v; }
  int read(const self^) safe { return self->x; }
  int take(self^) safe { return self->x; }
  const int^ get(const self^) safe { return ^const self->x; }
  void put(self^, const int^ r) safe {}
  V^ operator+=(self^, int v) safe {
    self->x += v;
    return self;
  }
};

// CHECK-LABEL: mir read_arg
// CHECK: = ^'{{[0-9]+}} two_phase _1;
void read_arg() safe {
  V v{1};
  mut v.set(v.read());
}

// The reborrow of a borrow passed as `self^` is two-phase too.
// CHECK-LABEL: mir reborrow
// CHECK: = ^'{{[0-9]+}} two_phase (*_1);
void reborrow(V^ p) safe {
  mut p.set(p.read());
}

void read_field() safe {
  V v{1};
  mut v.set(v.read() + v.x);
}

void branches(bool c) safe {
  V v{1};
  mut v.set(c ? v.read() : v.x);
}

void loop() safe {
  V v{0};
  while (v.read() < 10)
    mut v.set(v.read() + 1);
}

void compound_operator() safe {
  V v{1};
  mut v += v.read();
}

void mutable_argument() safe {
  V v{1};
  mut v.set(mut v.take()); // expected-note {{mutable borrow of 'v' created here}}
  // expected-note@-1 {{borrow later used here}}
  // expected-error@-2 {{cannot mutably borrow 'v' while it is mutably borrowed}}
}

// A shared borrow from an argument still in use at the call.
void borrowed_argument() safe {
  V v{1};
  mut v.put(v.get()); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  // expected-note@-1 {{shared borrow of 'v' created here}}
  // expected-note@-2 {{borrow later used here}}
}

void write_in_argument() safe {
  V v{1};
  mut v.set(v.x = 2); // expected-note {{mutable borrow of 'v' created here}}
  // expected-note@-1 {{borrow later used here}}
  // expected-error@-2 {{cannot write to 'v.x' while it is mutably borrowed}}
}

// The reservation conflicts with a mutable borrow still in use.
void reserved_while_borrowed() safe {
  V v{1};
  V^ q = ^v; // expected-note 2 {{mutable borrow of 'v' created here}}
  mut v.set(v.read()); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}} \
                       // expected-error {{cannot borrow 'v' while it is mutably borrowed}}
  q->x = 1; // expected-note 2 {{borrow later used here, through 'q'}}
}

// Only the object argument is two-phase.
void set_free(V^ v, int x) safe;
void explicit_borrow() safe {
  V v{1};
  set_free(^v, v.read()); // expected-error {{cannot borrow 'v' while it is mutably borrowed}}
  // expected-note@-1 {{mutable borrow of 'v' created here}}
  // expected-note@-2 {{borrow later used here}}
}
