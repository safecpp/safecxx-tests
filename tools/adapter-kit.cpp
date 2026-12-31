// The C++ adapter kit end to end: the port report of a small C++ module
// (Inputs/adapter-kit) becomes C ABI shims, a C header, forwarders and a Rust
// crate. A C++ driver records calls through the shims; the crate replays
// them against the port, first while every stub calls the C++ code, then
// with four functions ported correctly and one ported wrongly. Last, a C++
// caller of the ported functions links against the Rust port.
// The crate it writes links libstdc++.
// REQUIRES: safecxx, safecxx-scripts, cargo, llvm-ar, libstdc++
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-port-report=%t/report.json %S/Inputs/adapter-kit/shapes.cpp
// RUN: %adapter_kit %t/report.json -I shapes.h --scratch Scratch -o %t/kit | FileCheck %s --check-prefix=SUMMARY
// SUMMARY: 30 functions, 30 bridged (4 on the C path, 28 replayable)
// RUN: FileCheck %s --check-prefix=KIT --input-file=%t/kit/kit.json

// The C header is C; the forwarders and the shims, with recording, compile
// with the fork.
// RUN: %safecxx -x c -std=c11 -fsyntax-only -Wall -Werror %t/kit/cxx/safecxx_kit.h
// RUN: %safecxx -std=c++20 -fsyntax-only -DSKIT_FORWARD_ALL -I %S/Inputs/adapter-kit %t/kit/cxx/safecxx_kit_forward.cpp

// The C++ side as a static library, and a driver that records calls.
// RUN: %safecxx -std=c++20 -c %S/Inputs/adapter-kit/shapes.cpp -o %t/shapes.o
// RUN: %safecxx -std=c++20 -c -DSAFECXX_KIT_RECORD -I %S/Inputs/adapter-kit %t/kit/cxx/safecxx_kit.cpp -o %t/kit.o
// RUN: %llvm_ar rcs %t/libshapes.a %t/shapes.o %t/kit.o
// RUN: %safecxx -std=c++20 -I %t/kit/cxx %S/Inputs/adapter-kit/driver.cpp %t/libshapes.a -lstdc++ -o %t/driver
// RUN: env SAFECXX_KIT_RECORD=%t/calls.jsonl %t/driver | FileCheck %s --check-prefix=DRIVER
// DRIVER: dot 11
// DRIVER: area 12
// DRIVER: first 5
// DRIVER: sum 6
// DRIVER: checksum 31810
// DRIVER: xor_bytes 241 4
// DRIVER: scale 0.375
// DRIVER: counter 42
// DRIVER: squares 4: 0 1 4 9
// DRIVER: ramp 4 3
// DRIVER: total 15 3
// DRIVER: corners 2
// DRIVER: greet 9
// DRIVER: length 5
// DRIVER: unbox 9
// DRIVER: half 1 5 0
// DRIVER: or_zero 3 0
// DRIVER: shape_area 12 20
// DRIVER: digit 8 0 23 1
// DRIVER: append_squares 24 4
// DRIVER: words 34 2
// DRIVER: count_distinct 3
// RUN: FileCheck %s --check-prefix=RECORD --input-file=%t/calls.jsonl

// Every stub calls the C++ code, so every call replays.
// RUN: env CARGO_TARGET_DIR=%t/target SAFECXX_KIT_LIB_DIR=%t SAFECXX_KIT_LIBS=shapes %cargo build --offline --quiet --manifest-path %t/kit/rust/Cargo.toml
// RUN: %t/target/debug/replay %t/calls.jsonl | FileCheck %s --check-prefix=REPLAY
// REPLAY: replayed: 32 passed, 0 failed, 0 skipped

// Port dot, squares, shape_area and append_squares correctly, and fill and
// xor_bytes wrongly: replay catches both. Bytes are compared as bytes.
// RUN: sed -i -e 's/crate::cxx::dot(a, b)/a.x * b.x + a.y * b.y/' -e 's/crate::cxx::squares(n)/(0..n).map(|i| i * i).collect()/' -e 's/crate::cxx::fill(v, s)/for x in s.iter_mut() { *x = v + 1; }/' %t/kit/rust/src/port.rs
// RUN: sed -i -e 's/crate::cxx::shape_area(s)/match s { Shape::Empty => 0, Shape::Circle(r) => 3 * r * r, Shape::Rect(r) => (r.max.x - r.min.x) * (r.max.y - r.min.y) }/' -e 's/crate::cxx::append_squares(n, v)/for i in 0..n { v.push(i * i); }/' -e 's/crate::cxx::xor_bytes(key, s)/for b in s.iter_mut() { *b ^= key; } s[0] = 0;/' %t/kit/rust/src/port.rs
// RUN: sed -i -e 's/crate::cxx::count_distinct(s, scratch)/scratch.slots = vec![0; 16]; let mut n = 0; for x in s { let h = (*x \& 15) as usize; if scratch.slots[h] == 0 { n += 1; scratch.slots[h] = 1; } } n/' %t/kit/rust/src/port.rs
// RUN: env CARGO_TARGET_DIR=%t/target SAFECXX_KIT_LIB_DIR=%t SAFECXX_KIT_LIBS=shapes %cargo build --offline --quiet --manifest-path %t/kit/rust/Cargo.toml
// RUN: not %t/target/debug/replay %t/calls.jsonl | FileCheck %s --check-prefix=PORTED
// PORTED: line 6: argument 1 after the call: expected Array([Number("7"), Number("7"), Number("7")]), got Array([Number("8"), Number("8"), Number("8")])
// PORTED: line 8: argument 1 after the call: 3 bytes expected, 3 got; first difference at offset 0: expected f1f2f3, got 00f2f3
// PORTED: replayed: 30 passed, 2 failed, 0 skipped

// A C++ caller reaches the Rust dot, squares and append_squares through
// their forwarders; the C++ definitions are left out. squares returns a Vec,
// which crosses as a buffer the C++ side copies into a std2::vector;
// append_squares's &mut Vec crosses encoded, and comes back encoded.
// RUN: env CARGO_TARGET_DIR=%t/target-lib %cargo build --offline --quiet --lib --manifest-path %t/kit/rust/Cargo.toml
// RUN: %safecxx -std=c++20 -c -DPORTED_DOT -DPORTED_SQUARES -DPORTED_APPEND_SQUARES -DPORTED_COUNT_DISTINCT %S/Inputs/adapter-kit/shapes.cpp -o %t/shapes-ported.o
// RUN: %llvm_ar rcs %t/libshapes-ported.a %t/shapes-ported.o %t/kit.o
// RUN: %safecxx -std=c++20 -c -DSKIT_FORWARD_dot -DSKIT_FORWARD_squares -DSKIT_FORWARD_append_squares -DSKIT_FORWARD_count_distinct -I %S/Inputs/adapter-kit %t/kit/cxx/safecxx_kit_forward.cpp -o %t/forward.o
// RUN: %safecxx -std=c++20 -I %S/Inputs/adapter-kit %S/Inputs/adapter-kit/caller.cpp %t/forward.o -Wl,--start-group %t/target-lib/debug/libskit_port.a %t/libshapes-ported.a -Wl,--end-group -lstdc++ -lpthread -ldl -lm -o %t/caller
// RUN: %t/caller | FileCheck %s --check-prefix=CALLER
// CALLER: dot from rust 11
// CALLER: squares from rust 30
// CALLER: append_squares from rust 5 9
// CALLER: count_distinct from rust 4

// KIT:      "name": "Counter::inc",
// KIT:        "bridged": true,
// KIT:        "shim": "skit_Counter__inc",
// KIT-NEXT:   "export": "skit_rs_Counter__inc",
// KIT-NEXT:   "c_path": false,
// KIT-NEXT:   "c_path_reasons": [
// KIT-NEXT:     "member function"
// KIT:        "replayable": true,
// KIT:        "name": "Bag::count",
// KIT:        "replayable": false,
// KIT:        "name": "dot",
// KIT:        "c_path": false,
// KIT:          "boundary": "const skit_Point* a"
// KIT:        "name": "area",
// KIT:        "c_path_reasons": [
// KIT-NEXT:     "parameter 'r' is Rect"
// KIT:          "boundary": "skit_Rect r"
// The boundary loses lifetimes; the kit says which arguments a returned
// borrow comes from.
// KIT:        "name": "first",
// KIT:          "boundary": "const int32_t*"
// KIT:        "result_borrows_from": [
// KIT-NEXT:     "x"
// KIT-NEXT:   ]
// KIT:        "name": "sum",
// KIT:          "boundary": "const int32_t* s_ptr, size_t s_len"
// KIT:        "name": "checksum",
// KIT:        "c_path": true,
// KIT:        "name": "divmod",
// KIT:        "c_path": true,
// KIT:        "name": "scale",
// KIT:        "c_path": true,
// Owned values cross as their contents; a returned Vec or String is a
// malloc'd buffer the receiver frees.
// KIT:        "name": "squares",
// KIT:          "boundary": "skit_buf"
// KIT:        "name": "total",
// KIT:          "boundary": "const int32_t* v_ptr, size_t v_len"
// KIT:        "name": "greet",
// KIT:          "rust": "&'l0 str",
// KIT-NEXT:     "boundary": "const char* name_ptr, size_t name_len"
// KIT:        "name": "boxed",
// KIT:          "rust": "Box<Point>",
// KIT-NEXT:     "boundary": "skit_Point"
// KIT:        "name": "half",
// KIT:          "rust": "Option<i32>",
// KIT-NEXT:     "boundary": "skit_opt_i32"
// Deep values cross as their encoding: a pointer and length in, a buffer
// out, and for a mutable borrow both.
// KIT:        "name": "shape_area",
// KIT:          "rust": "Shape",
// KIT-NEXT:     "boundary": "const uint8_t* s_ptr, size_t s_len"
// KIT:        "name": "digit",
// KIT:          "rust": "Result<i32, String>",
// KIT-NEXT:     "boundary": "skit_buf"
// KIT:        "name": "append_squares",
// KIT:          "rust": "&'l0 mut Vec<i32>",
// KIT-NEXT:     "boundary": "const uint8_t* v_ptr, size_t v_len, skit_buf* v_out"
// KIT:        "name": "words",
// KIT:          "rust": "Vec<String>",
// KIT-NEXT:     "boundary": "skit_buf"
// A scratch argument isn't passed: each side uses its own value.
// KIT:        "name": "count_distinct",
// KIT:          "boundary": "const int32_t* s_ptr, size_t s_len"
// KIT:          "boundary": "(scratch: not passed)"
// KIT:        "types": [
// KIT:          "name": "Bag",
// KIT-NEXT:     "boundary": "opaque",
// KIT:          "name": "Shape",
// KIT-NEXT:     "boundary": "deep",

// Mutable borrows are recorded before and after the call.
// RECORD: {"fn":"dot","args":[{"x":1,"y":2},{"x":3,"y":4}],"after":[null,null],"result":11}
// RECORD: {"fn":"bump","args":[{"x":1,"y":2}],"after":[{"x":2,"y":2}],"result":null}
// RECORD: {"fn":"area","args":[{"min":{"x":0,"y":0},"max":{"x":3,"y":4}}],"after":[null],"result":12}
// RECORD: {"fn":"first","args":[5,6],"after":[null,null],"result":5}
// RECORD: {"fn":"sum","args":{{\[\[}}1,2,3]],"after":[null],"result":6}
// RECORD: {"fn":"fill","args":[7,[1,2,3]],"after":[null,[7,7,7]],"result":null}
// Byte slices and Vecs of bytes are recorded as hex.
// RECORD: {"fn":"checksum","args":["01020304"],"after":[null],"result":31810}
// RECORD: {"fn":"xor_bytes","args":[240,"010203"],"after":[null,"f1f2f3"],"result":null}
// RECORD: {"fn":"divmod","args":[17,5,0],"after":[null,null,3],"result":null}
// RECORD: {"fn":"scale","args":[1.5,0.25],"after":[null,null],"result":0.375}
// RECORD: {"fn":"Counter::inc","args":[{"n":41}],"after":[{"n":42}],"result":null}
// RECORD: {"fn":"Counter::get","args":[{"n":42}],"after":[null],"result":42}
// RECORD: {"fn":"squares","args":[4],"after":[null],"result":[0,1,4,9]}
// RECORD: {"fn":"ramp","args":[4],"after":[null],"result":"00010203"}
// RECORD: {"fn":"total","args":{{\[\[}}4,5,6]],"after":[null],"result":15}
// RECORD: {"fn":"total_ref","args":{{\[\[}}4,5,6]],"after":[null],"result":3}
// RECORD: {"fn":"corners","args":[{"min":{"x":0,"y":0},"max":{"x":3,"y":4}}],"after":[null],"result":[{"x":0,"y":0},{"x":3,"y":4}]}
// RECORD: {"fn":"greet","args":["say \"hi\"\u000a"],"after":[null],"result":"say \"hi\"\u000a"}
// RECORD: {"fn":"length","args":["hello"],"after":[null],"result":5}
// RECORD: {"fn":"boxed","args":[3],"after":[null],"result":{"x":3,"y":6}}
// RECORD: {"fn":"unbox","args":[{"x":3,"y":6}],"after":[null],"result":9}
// RECORD: {"fn":"half","args":[10],"after":[null],"result":5}
// RECORD: {"fn":"half","args":[3],"after":[null],"result":null}
// RECORD: {"fn":"or_zero","args":[{"x":1,"y":2}],"after":[null],"result":3}
// RECORD: {"fn":"or_zero","args":[null],"after":[null],"result":0}
// Deep values are recorded as the hex of their encoding.
// RECORD: {"fn":"shape_area","args":["0100000002000000"],"after":[null],"result":12}
// RECORD: {"fn":"shape_area","args":["0200000000000000000000000500000004000000"],"after":[null],"result":20}
// RECORD: {"fn":"digit","args":[55],"after":[null],"result":"0000000007000000"}
// RECORD: {"fn":"digit","args":[120],"after":[null],"result":"010000000b000000000000006e6f742061206469676974"}
// RECORD: {"fn":"append_squares","args":[3,"010000000000000007000000"],"after":[null,"040000000000000007000000000000000100000004000000"],"result":null}
// RECORD: {"fn":"words","args":[],"after":[],"result":"0200000000000000040000000000000064656570060000000000000076616c756573"}
// RECORD: {"fn":"count_distinct","args":{{\[\[}}1,17,2,3],null],"after":[null,null],"result":3}
