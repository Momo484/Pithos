#include "utils/magic_bitboards.hpp"

#include <bit>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

#include "types/square.hpp"

// Magic bitboard support. Holds the naive slider generation (the reference used
// when building tables) and the search for the magic multipliers that compress
// a square's relevant occupancy into a small table index.

namespace magic_bitboards {

namespace {
std::array<std::array<Bitboard, kRookTableSize>, Square::kNumSquares>
    rook_attack_table{};
std::array<std::array<Bitboard, kBishopTableSize>, Square::kNumSquares>
    bishop_attack_table{};
}  // namespace

Bitboard GenerateRookAttacks(Square start, Bitboard blockers) {
  // Slides each ray to the edge, stopping on (and including) a blocker.
  return RayCast(start, kNorth, blockers) | RayCast(start, kSouth, blockers) |
         RayCast(start, kEast, blockers) | RayCast(start, kWest, blockers);
}

Bitboard GenerateBishopAttacks(Square start, Bitboard blockers) {
  // Slides each diagonal ray to the edge, stopping on (and including) a
  // blocker.
  return RayCast(start, kNorthEast, blockers) |
         RayCast(start, kNorthWest, blockers) |
         RayCast(start, kSouthEast, blockers) |
         RayCast(start, kSouthWest, blockers);
}

namespace {

// Finds a magic multiplier for `square` (relevant occupancy `mask`).
// `generateAttacks` is the naive slider, used both to learn the true attack set
// for every subset of `mask` and to test candidate magics.
//
// A candidate is rejected the moment two subsets with *different* attack sets
// land on the same index. Magics where colliding subsets share an attack set
// are fine (that is normal and expected, and is why a perfect hash is
// possible).
uint64_t FindMagic(Square square, Bitboard mask,
                   Bitboard (*generate_attacks)(Square, Bitboard),
                   std::mt19937_64& gen) {
  const int bits = std::popcount(mask);
  const int shift = 64 - bits;
  const std::size_t n = std::size_t(1) << bits;

  // Every subset of the relevant mask (carry-rippler) and its true attacks.
  std::vector<Bitboard> subsets;
  std::vector<Bitboard> attacks;
  subsets.reserve(n);
  attacks.reserve(n);
  Bitboard occ = 0ULL;
  do {
    subsets.push_back(occ);
    attacks.push_back(generate_attacks(square, occ));
    occ = (occ - mask) & mask;
  } while (occ != 0ULL);

  std::uniform_int_distribution<uint64_t> dis(
      std::numeric_limits<uint64_t>::min(),
      std::numeric_limits<uint64_t>::max());

  std::vector<Bitboard> table(n);
  // epoch[idx] records which candidate last wrote table[idx]. Comparing it to
  // the current stamp says whether that slot is set for *this* candidate, so
  // the table never has to be cleared between candidates.
  std::vector<uint32_t> epoch(n, 0);
  uint32_t stamp = 0;

  while (true) {
    ++stamp;
    uint64_t magic_candidate = dis(gen) & dis(gen) & dis(gen);
    // Sparse candidates with enough high bits are far likelier to succeed.
    if (std::popcount((mask * magic_candidate) & 0xFF00000000000000) < 6) {
      continue;
    }
    bool valid_candidate = true;
    for (std::size_t i = 0; i < n; ++i) {
      unsigned idx = (subsets[i] * magic_candidate) >> shift;
      if (epoch[idx] != stamp) {
        epoch[idx] = stamp;
        table[idx] = attacks[i];
      } else if (table[idx] != attacks[i]) {
        valid_candidate = false;
        break;
      }
    }
    if (valid_candidate) {
      return magic_candidate;
    }
  }
}

}  // namespace

uint64_t FindRookMagic(Square square) {
  // Seeded per square so each magic is reproducible and independent of call
  // order.
  std::mt19937_64 gen(0x9E3779B97F4A7C15ULL + square.SquareToIndex());
  return FindMagic(square, kRookRelevant[square.SquareToIndex()],
                   GenerateRookAttacks, gen);
}

uint64_t FindBishopMagic(Square square) {
  std::mt19937_64 gen(0xC2B2AE3D27D4EB4FULL + square.SquareToIndex());
  return FindMagic(square, kBishopRelevant[square.SquareToIndex()],
                   GenerateBishopAttacks, gen);
}

// Builds both attack tables: for every square, walk every subset of the
// relevant mask (carry-rippler) and store the naive attack at the index the
// magic number maps it to.
void InitMagicBitboards() {
  // Fill the rook attack table.
  for (int sq = 0; sq < 64; ++sq) {
    uint64_t magic = kRookMagics[sq];
    Bitboard relevant = kRookRelevant[sq];
    int shift = kRookShifts[sq];
    Bitboard occ = 0ULL;
    do {
      int idx = (occ * magic) >> shift;
      rook_attack_table[sq][idx] =
          GenerateRookAttacks(Square::FromIndex(sq), occ);
      occ = (occ - relevant) & relevant;
    } while (occ != 0);
  }
  // Fill the bishop attack table.
  for (int sq = 0; sq < 64; ++sq) {
    uint64_t magic = kBishopMagics[sq];
    Bitboard relevant = kBishopRelevant[sq];
    int shift = kBishopShifts[sq];
    Bitboard occ = 0ULL;
    do {
      int idx = (occ * magic) >> shift;
      bishop_attack_table[sq][idx] =
          GenerateBishopAttacks(Square::FromIndex(sq), occ);
      occ = (occ - relevant) & relevant;
    } while (occ != 0);
  }
}

// Index straight into the rook table with ((occupancy & relevant) * magic)
// >> shift.
Bitboard rook_attacks(int index, Bitboard occupancy) {
  return rook_attack_table[index][((occupancy & kRookRelevant[index]) *
                                   kRookMagics[index]) >>
                                  kRookShifts[index]];
}

// Same again for the bishop table.
Bitboard bishop_attacks(int index, Bitboard occupancy) {
  return bishop_attack_table[index][((occupancy & kBishopRelevant[index]) *
                                     kBishopMagics[index]) >>
                                    kBishopShifts[index]];
}

// Rook and bishop attacks OR'd together — a queen's moves are their union.
Bitboard queen_attacks(int index, Bitboard occupancy) {
  return rook_attacks(index, occupancy) | bishop_attacks(index, occupancy);
}
}  // namespace magic_bitboards
