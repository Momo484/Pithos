// Standalone tool: searches for rook/bishop magic multipliers and prints them
// as C++ array literals, ready to paste into magic_bitboards.hpp. It also prints
// the per-square shifts and re-verifies every magic against the naive slider, so
// a bad magic can never be silently baked in.
//
// Build:  cmake --build build --target generate_magics
// Run:    ./build/generate_magics

#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "utils/magic_bitboards.hpp"

using magic_bitboards::FindBishopMagic;
using magic_bitboards::FindRookMagic;
using magic_bitboards::GenerateBishopAttacks;
using magic_bitboards::GenerateRookAttacks;
using magic_bitboards::kBishopRelevant;
using magic_bitboards::kBishopShifts;
using magic_bitboards::kRookRelevant;
using magic_bitboards::kRookShifts;

namespace {

// Rebuilds the attack table for one square from a candidate magic and checks it
// agrees with the naive slider for every subset of the relevant mask.
bool VerifyMagic(Square square, Bitboard mask, int shift, uint64_t magic,
                 Bitboard (*generate_attacks)(Square, Bitboard)) {
  const std::size_t n = std::size_t(1) << (64 - shift);
  std::vector<Bitboard> table(n, ~0ULL);

  Bitboard occ = 0ULL;
  do {
    unsigned idx = (occ * magic) >> shift;
    Bitboard attacks = generate_attacks(square, occ);
    if (table[idx] == ~0ULL) {
      table[idx] = attacks;
    } else if (table[idx] != attacks) {
      return false;
    }
    occ = (occ - mask) & mask;
  } while (occ != 0ULL);
  return true;
}

void PrintU64Array(const char* name, const std::array<uint64_t, 64>& values) {
  std::printf("constexpr std::array<Bitboard, Square::kNumSquares> %s = {\n",
              name);
  for (int i = 0; i < 64; ++i) {
    std::printf("    0x%016llxULL,%s", (unsigned long long)values[i],
                (i % 4 == 3) ? "\n" : " ");
  }
  std::printf("};\n\n");
}

void PrintIntArray(const char* name, const std::array<int, 64>& values) {
  std::printf("constexpr std::array<int, Square::kNumSquares> %s = {", name);
  for (int i = 0; i < 64; ++i) {
    if (i % 16 == 0) {
      std::printf("\n    ");
    }
    std::printf("%2d,", values[i]);
  }
  std::printf("\n};\n\n");
}

}  // namespace

int main() {
  std::array<uint64_t, 64> rook_magics{};
  std::array<uint64_t, 64> bishop_magics{};

  for (int i = 0; i < Square::kNumSquares; ++i) {
    Square sq = Square::FromIndex(i);
    rook_magics[i] = FindRookMagic(sq);
    bishop_magics[i] = FindBishopMagic(sq);
  }

  // Cross-check every magic against the naive slider before printing it.
  bool all_valid = true;
  for (int i = 0; i < Square::kNumSquares; ++i) {
    Square sq = Square::FromIndex(i);
    if (!VerifyMagic(sq, kRookRelevant[i], kRookShifts[i], rook_magics[i],
                     GenerateRookAttacks)) {
      std::fprintf(stderr, "rook magic failed verification at square %d\n", i);
      all_valid = false;
    }
    if (!VerifyMagic(sq, kBishopRelevant[i], kBishopShifts[i], bishop_magics[i],
                     GenerateBishopAttacks)) {
      std::fprintf(stderr, "bishop magic failed verification at square %d\n",
                   i);
      all_valid = false;
    }
  }

  std::printf("// cross-check: %s\n\n",
              all_valid ? "all magics verified against the naive slider"
                        : "VERIFICATION FAILED - do not use these magics");

  PrintU64Array("kRookMagics", rook_magics);
  PrintU64Array("kBishopMagics", bishop_magics);
  PrintIntArray("ROOK_SHIFTS", kRookShifts);
  PrintIntArray("BISHOP_SHIFTS", kBishopShifts);

  return all_valid ? 0 : 1;
}
