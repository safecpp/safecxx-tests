// Shared by the std2 differential fuzz drivers in this directory.
//
// A driver defines LLVMFuzzerTestOneInput: it reads a sequence of operations
// from the input bytes, applies each one to a std2 type and to the std type
// it stands for, and FUZZ_CHECKs that they agree. Built with
// -fsanitize=address,undefined, a memory error in std2's unsafe code aborts
// the run even when the results agree.
//
// Two ways to run a driver:
//   - stand-alone (the default): main() below feeds it pseudo-random inputs,
//     the same ones on every run. `driver [inputs] [seed]`; this is what the
//     lit tests do.
//   - under libFuzzer, which mutates inputs toward new code coverage: compile
//     with -DFUZZ_LIBFUZZER -fsanitize=fuzzer,address,undefined
//     (test/tools/fuzz-std2.sh does this).
#ifndef SAFECXX_TEST_FUZZ_H
#define SAFECXX_TEST_FUZZ_H

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#define FUZZ_CHECK(cond)                                                       \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::fprintf(stderr, "FUZZ_CHECK failed: %s (%s:%d)\n", #cond, __FILE__, \
                   __LINE__);                                                  \
      std::abort();                                                            \
    }                                                                          \
  } while (0)

// Reads the fuzz input as a stream of small numbers. Past the end it gives
// zeros, so every input is a valid, finite sequence of operations.
class FuzzInput {
  const std::uint8_t *Data;
  std::size_t Size;
  std::size_t Pos = 0;

public:
  FuzzInput(const std::uint8_t *D, std::size_t N) : Data(D), Size(N) {}

  bool done() const { return Pos >= Size; }

  unsigned byte() { return Pos < Size ? Data[Pos++] : 0; }

  // A number in [0, Bound), or 0 when Bound is 0.
  std::size_t below(std::size_t Bound) {
    if (Bound == 0)
      return 0;
    unsigned Lo = byte();
    unsigned Hi = byte();
    return (Lo | (Hi << 8)) % Bound;
  }

  // A small signed value, so that equal elements are common.
  int value() { return static_cast<int>(byte() % 16) - 4; }
};

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *Data,
                                      std::size_t Size);

#ifndef FUZZ_LIBFUZZER
int main(int argc, char **argv) {
  long Inputs = argc > 1 ? std::atol(argv[1]) : 2000;
  std::uint64_t State =
      argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 0x9e3779b97f4a7c15ull;
  static std::uint8_t Buffer[4096];
  for (long I = 0; I < Inputs; ++I) {
    auto Next = [&State] {
      State ^= State << 13;
      State ^= State >> 7;
      State ^= State << 17;
      return State;
    };
    // Mostly short inputs, some long: short ones cover the edge cases of
    // empty and tiny containers, long ones the growth paths.
    std::size_t Size = Next() % (I % 8 == 0 ? sizeof(Buffer) : 96);
    for (std::size_t J = 0; J < Size; ++J)
      Buffer[J] = static_cast<std::uint8_t>(Next() >> 32);
    LLVMFuzzerTestOneInput(Buffer, Size);
  }
  std::printf("fuzz ok: %ld inputs\n", Inputs);
  return 0;
}
#endif

#endif // SAFECXX_TEST_FUZZ_H
