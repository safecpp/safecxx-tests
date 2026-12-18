// Calls each replayable shim once, as a recording driver would.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "safecxx_kit.h"

int main() {
  skit_Point a { 1, 2 };
  skit_Point b { 3, 4 };
  std::printf("dot %d\n", skit_dot(&a, &b));
  skit_bump(&a);
  skit_Rect r { { 0, 0 }, { 3, 4 } };
  std::printf("area %d\n", skit_area(r));
  int32_t x = 5, y = 6;
  std::printf("first %d\n", *skit_first(&x, &y));
  int32_t v[3] = { 1, 2, 3 };
  std::printf("sum %d\n", skit_sum(v, 3));
  skit_fill(7, v, 3);
  uint8_t bytes[4] = { 1, 2, 3, 4 };
  std::printf("checksum %u\n", skit_checksum(bytes, 4));
  skit_xor_bytes(0xf0, bytes, 3);
  std::printf("xor_bytes %u %u\n", bytes[0], bytes[3]);
  int32_t q = 0;
  skit_divmod(17, 5, &q);
  std::printf("scale %g\n", skit_scale(1.5, 0.25f));
  skit_Counter c { 41 };
  skit_Counter__inc(&c);
  std::printf("counter %d\n", skit_Counter__get(&c));

  // Owned values: returned buffers are the caller's to free.
  skit_buf sq = skit_squares(4);
  const int32_t* squares = (const int32_t*)sq.ptr;
  std::printf("squares %zu: %d %d %d %d\n", sq.len, squares[0], squares[1], squares[2], squares[3]);
  std::free(sq.ptr);
  skit_buf rb = skit_ramp(4);
  std::printf("ramp %zu %u\n", rb.len, ((const uint8_t*)rb.ptr)[3]);
  std::free(rb.ptr);
  int32_t xs[3] = { 4, 5, 6 };
  std::printf("total %d %d\n", skit_total(xs, 3), skit_total_ref(xs, 3));
  skit_buf cs = skit_corners(r);
  std::printf("corners %zu\n", cs.len);
  std::free(cs.ptr);
  const char* name = "say \"hi\"\n";
  skit_buf g = skit_greet(name, std::strlen(name));
  std::printf("greet %zu\n", g.len);
  std::free(g.ptr);
  std::printf("length %d\n", skit_length("hello", 5));
  skit_Point boxed = skit_boxed(3);
  std::printf("unbox %d\n", skit_unbox(boxed));
  skit_opt_i32 h = skit_half(10);
  skit_opt_i32 none = skit_half(3);
  std::printf("half %d %d %d\n", h.some, h.value, none.some);
  skit_opt_Point p { true, { 1, 2 } };
  int32_t some_sum = skit_or_zero(p);
  p.some = false;
  std::printf("or_zero %d %d\n", some_sum, skit_or_zero(p));

  // Deep values, written and read in the kit's encoding: little-endian,
  // u32 tags, u64 lengths.
  const uint8_t circle[] = { 1, 0, 0, 0, 2, 0, 0, 0 };
  const uint8_t rect[] = { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0 };
  std::printf("shape_area %d %d\n", skit_shape_area(circle, sizeof circle),
              skit_shape_area(rect, sizeof rect));
  skit_buf ok = skit_digit('7');
  skit_buf err = skit_digit('x');
  std::printf("digit %zu %u %zu %u\n", ok.len, ((const uint8_t*)ok.ptr)[0], err.len,
              ((const uint8_t*)err.ptr)[0]);
  std::free(ok.ptr);
  std::free(err.ptr);
  const uint8_t seven[] = { 1, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0 };
  skit_buf grown { nullptr, 0 };
  skit_append_squares(3, seven, sizeof seven, &grown);
  std::printf("append_squares %zu %u\n", grown.len, ((const uint8_t*)grown.ptr)[0]);
  std::free(grown.ptr);
  skit_buf ws = skit_words();
  std::printf("words %zu %u\n", ws.len, ((const uint8_t*)ws.ptr)[0]);
  std::free(ws.ptr);

  // A scratch argument isn't part of the C signature.
  int32_t ds[4] = { 1, 17, 2, 3 };
  std::printf("count_distinct %d\n", skit_count_distinct(ds, 4));
  return 0;
}
