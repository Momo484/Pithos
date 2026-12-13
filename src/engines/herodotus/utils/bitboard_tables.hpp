#pragma once
#include <array>
#include <bit>
#include <cstdlib>

#include "types/bitboard.hpp"
#include "types/square.hpp"

// Compile-time lookup tables used by move generation: squares between two
// aligned squares, and the attack sets for knights and kings. Everything here
// is constexpr, so the tables exist with no runtime initialisation cost.

namespace bitboard_tables {

// Generates a 64x64 lookup table where Between[sq1][sq2] has bits set
// for all squares strictly between two aligned squares on a rank, file,
// or diagonal. Returns 0 if sq1 and sq2 are not aligned.
constexpr std::array<std::array<Bitboard, Square::kNumSquares>,
                     Square::kNumSquares>
GenerateBetween() {
  std::array<std::array<Bitboard, Square::kNumSquares>, Square::kNumSquares>
      table{};
  for (int sq1 = 0; sq1 < Square::kNumSquares; ++sq1) {
    int r1 = sq1 >> 3, f1 = sq1 & 7;
    for (int sq2 = 0; sq2 < Square::kNumSquares; ++sq2) {
      int r2 = sq2 >> 3, f2 = sq2 & 7;
      int dr = r2 - r1, df = f2 - f1;

      Bitboard b = 0;
      if (dr == 0 && df != 0) {
        int step = df > 0 ? 1 : -1;
        for (int f = f1 + step; f != f2; f += step) {
          b |= 1ULL << (r1 * 8 + f);
        }
      } else if (df == 0 && dr != 0) {
        int step = dr > 0 ? 1 : -1;
        for (int r = r1 + step; r != r2; r += step) {
          b |= 1ULL << (r * 8 + f1);
        }
      } else {
        int adr = dr >= 0 ? dr : -dr;
        int adf = df >= 0 ? df : -df;
        if (adr == adf && adr != 0) {
          int rs = dr > 0 ? 1 : -1;
          int fs = df > 0 ? 1 : -1;
          for (int r = r1 + rs, f = f1 + fs; r != r2; r += rs, f += fs) {
            b |= 1ULL << (r * 8 + f);
          }
        }
      }
      table[sq1][sq2] = b;
    }
  }
  return table;
}

inline constexpr auto kBetween = GenerateBetween();

// The generated table in use throughout the code, as a result of the generator
// above.

// Convenience wrapper: accepts bitboard masks (single-bit) and returns squares
// strictly between them. Extracts the square index via ctzll internally.
inline Bitboard BetweenSquares(Bitboard sq1, Bitboard sq2) {
  return kBetween[std::countr_zero(sq1)][std::countr_zero(sq2)];
}

// Precomputed knight attack table [square_index -> attacked squares bitmask].
constexpr std::array<Bitboard, Square::kNumSquares> GenerateKnightAttacks() {
  std::array<Bitboard, Square::kNumSquares> table{};
  for (int i = 0; i < Square::kNumSquares; ++i) {
    Bitboard cur_pos = 1ULL << i;
    Bitboard attacks =
        ((cur_pos << 17) & ~(kFileA)) | ((cur_pos << 15) & ~(kFileH)) |
        ((cur_pos << 10) & ~(kFileA | kFileB)) |
        ((cur_pos << 6) & ~(kFileG | kFileH)) | ((cur_pos >> 15) & ~(kFileA)) |
        ((cur_pos >> 17) & ~(kFileH)) | ((cur_pos >> 6) & ~(kFileA | kFileB)) |
        ((cur_pos >> 10) & ~(kFileG | kFileH));
    table[i] = attacks;
  }
  return table;
}

// The generated table in use throughout move generation.
inline constexpr auto kKnightAttacks = GenerateKnightAttacks();

// Precomputed king attack table [square_index -> attacked squares bitmask].
// Generate all 8 pseudo-legal king moves.
// Each shift direction is masked to prevent horizontal wraparound.
// The file masks here filter the TARGET square after the shift:
//   - Shifts that increase file (+1) wrap from h-file to a-file,
//     so mask out a-file targets: & ~FILE_A
//   - Shifts that decrease file (-1) wrap from a-file to h-file,
//     so mask out h-file targets: & ~FILE_H
// Vertical-only shifts (<< 8 / >> 8) don't change file, so no
// wraparound — the bits simply shift off the board at rank 8/1.
//
// Direction   Shift   File change   Wrap from   Target mask
// ─────────────────────────────────────────────────────────
// east        << 1    +1            h-file      ~FILE_A
// west        >> 1    -1            a-file      ~FILE_H
// north-east  << 9    +1            h-file      ~FILE_A
// north-west  << 7    -1            a-file      ~FILE_H
// south-east  >> 7    +1            h-file      ~FILE_A
// south-west  >> 9    -1            a-file      ~FILE_H
// north       << 8     0            —           none
// south       >> 8     0            —           none

// Then, separate into open squares (empty) and captures (enemy),
// discarding any squares occupied by friendly pieces.
constexpr std::array<Bitboard, Square::kNumSquares> GenerateKingAttacks() {
  std::array<Bitboard, Square::kNumSquares> table{};
  for (int i = 0; i < Square::kNumSquares; ++i) {
    Bitboard king_bb = 1ULL << i;
    table[i] = ((king_bb << 1) & ~kFileA) | ((king_bb >> 1) & ~kFileH) |
               (king_bb << 8) | (king_bb >> 8) | ((king_bb << 7) & ~kFileH) |
               ((king_bb << 9) & ~kFileA) | ((king_bb >> 7) & ~kFileA) |
               ((king_bb >> 9) & ~kFileH);
  }
  return table;
}

// The generated table in use throughout move generation.
inline constexpr auto kKingAttacks = GenerateKingAttacks();

}  // namespace bitboard_tables
