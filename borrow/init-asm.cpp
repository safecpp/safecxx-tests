// An asm statement's outputs initialize the objects they name, as an
// assignment would; its inputs and read-write ('+') outputs are reads, so
// they must already be initialized.
// REQUIRES: safecxx
// RUN: %safecxx --target=x86_64-unknown-linux-gnu -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

bool output_initializes(unsigned long v) {
  bool zero;
  asm("test %[v], %[v]" : "=@ccz"(zero) : [v] "r"(v) : "cc");
  return zero;
}

unsigned long plain_output() {
  unsigned long r;
  asm("mov $1, %0" : "=r"(r));
  return r;
}

unsigned long read_write_needs_init() {
  unsigned long r; // expected-note {{'r' declared here}}
  asm("add $1, %0" : "+r"(r)); // expected-error {{cannot use uninitialized object 'r' of type 'unsigned long'}}
  return r;
}

unsigned long input_needs_init() {
  unsigned long in; // expected-note {{'in' declared here}}
  unsigned long out;
  asm("mov %1, %0" : "=r"(out) : "r"(in)); // expected-error {{cannot use uninitialized object 'in' of type 'unsigned long'}}
  return out;
}
