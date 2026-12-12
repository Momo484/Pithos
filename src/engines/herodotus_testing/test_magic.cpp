#include <array>
#include <bit>
#include <initializer_list>

#include <catch2/catch_test_macros.hpp>

#include "../herodotus/types/bitboard.hpp"
#include "../herodotus/utils/magic_bitboards.hpp"

namespace {

// Independent ray-walk reference (mirrors the semantics used to build the
// magic tables: slide along a ray until a blocker is hit).
Bitboard SlideRayRef(Bitboard pos, int shift, Bitboard mask, bool north,
                     Bitboard blockers) {
  Bitboard attacks = 0;
  while (pos) {
    pos = (north ? pos << shift : pos >> shift) & ~mask;
    if (pos == 0) {
      break;
    }
    attacks |= pos;
    if (pos & blockers) {
      break;
    }
  }
  return attacks;
}

Bitboard BishopAttacksRef(int sq, Bitboard blockers) {
  Bitboard pos = 1ULL << sq;
  Bitboard attacks = 0;
  attacks |= SlideRayRef(pos, 9, kFileA, true, blockers);
  attacks |= SlideRayRef(pos, 7, kFileH, true, blockers);
  attacks |= SlideRayRef(pos, 7, kFileA, false, blockers);
  attacks |= SlideRayRef(pos, 9, kFileH, false, blockers);
  return attacks;
}

Bitboard RookAttacksRef(int sq, Bitboard blockers) {
  Bitboard pos = 1ULL << sq;
  Bitboard attacks = 0;
  attacks |= SlideRayRef(pos, 1, kFileA, true, blockers);
  attacks |= SlideRayRef(pos, 1, kFileH, false, blockers);
  attacks |= SlideRayRef(pos, 8, 0, false, blockers);
  attacks |= SlideRayRef(pos, 8, 0, true, blockers);
  return attacks;
}

Bitboard QueenAttacksRef(int sq, Bitboard blockers) {
  return BishopAttacksRef(sq, blockers) | RookAttacksRef(sq, blockers);
}

const Bitboard kStartPosition = kRank1 | kRank2 | kRank7 | kRank8;
const Bitboard kCenterDense = 0x00FF00FF00FF00FFULL;  // checkerboard-ish
const Bitboard kBackRanks = kRank1 | kRank8;

// Build a bitboard from a list of square indices (rank * 8 + file).
Bitboard Squares(std::initializer_list<int> idx) {
  Bitboard bb = 0ULL;
  for (int i : idx) {
    bb |= 1ULL << i;
  }
  return bb;
}

}  // namespace

TEST_CASE("MagicBitboards: attacks match ray-walk reference", "[magic]") {
  magic_bitboards::InitMagicBitboards();

  const std::array<Bitboard, 4> occupancies = {kEmptyBoard, kStartPosition,
                                               kCenterDense, kBackRanks};

  for (int sq = 0; sq < Square::kNumSquares; ++sq) {
    for (Bitboard occ : occupancies) {
      INFO("square=" << sq << " occupancy=0x" << std::hex << occ);
      REQUIRE(magic_bitboards::bishop_attacks(sq, occ) ==
              BishopAttacksRef(sq, occ));
      REQUIRE(magic_bitboards::rook_attacks(sq, occ) ==
              RookAttacksRef(sq, occ));
      REQUIRE(magic_bitboards::queen_attacks(sq, occ) ==
              QueenAttacksRef(sq, occ));
    }
  }
}

TEST_CASE("MagicBitboards: relevant occupancy masks have canonical size",
          "[magic]") {
  // Canonical relevant-occupancy bit counts (rows rank 1..rank 8).
  // Source: chessprogramming.wiki (classical approach, magic bitboards).
  const std::array<std::array<int, 8>, 8> canonical_bishop = {{
      {{6, 5, 5, 5, 5, 5, 5, 6}},
      {{5, 5, 5, 5, 5, 5, 5, 5}},
      {{5, 5, 7, 7, 7, 7, 5, 5}},
      {{5, 5, 7, 9, 9, 7, 5, 5}},
      {{5, 5, 7, 9, 9, 7, 5, 5}},
      {{5, 5, 7, 7, 7, 7, 5, 5}},
      {{5, 5, 5, 5, 5, 5, 5, 5}},
      {{6, 5, 5, 5, 5, 5, 5, 6}},
  }};

  const std::array<std::array<int, 8>, 8> canonical_rook = {{
      {{12, 11, 11, 11, 11, 11, 11, 12}},
      {{11, 10, 10, 10, 10, 10, 10, 11}},
      {{11, 10, 10, 10, 10, 10, 10, 11}},
      {{11, 10, 10, 10, 10, 10, 10, 11}},
      {{11, 10, 10, 10, 10, 10, 10, 11}},
      {{11, 10, 10, 10, 10, 10, 10, 11}},
      {{11, 10, 10, 10, 10, 10, 10, 11}},
      {{12, 11, 11, 11, 11, 11, 11, 12}},
  }};

  for (int sq = 0; sq < Square::kNumSquares; ++sq) {
    int rank = sq / 8;  // 0 = rank 1
    int file = sq % 8;

    INFO("square=" << sq);
    REQUIRE(std::popcount(magic_bitboards::kBishopRelevant[sq]) ==
            canonical_bishop[rank][file]);
    REQUIRE(std::popcount(magic_bitboards::kRookRelevant[sq]) ==
            canonical_rook[rank][file]);
  }
}

TEST_CASE("MagicBitboards: rayCast stops at board edges", "[magic][raycast]") {
  using magic_bitboards::kEast;
  using magic_bitboards::kNorth;
  using magic_bitboards::kNorthEast;
  using magic_bitboards::kNorthWest;
  using magic_bitboards::kSouth;
  using magic_bitboards::kSouthEast;
  using magic_bitboards::kSouthWest;
  using magic_bitboards::kWest;
  using magic_bitboards::RayCast;

  // ── a1 (corner: only north, east and the NE diagonal survive) ──
  const Square a1{0, 0};
  REQUIRE(RayCast(a1, kNorth, 0ULL) ==
          Squares({8, 16, 24, 32, 40, 48, 56}));  // a2..a8
  REQUIRE(RayCast(a1, kEast, 0ULL) ==
          Squares({1, 2, 3, 4, 5, 6, 7}));  // b1..h1
  REQUIRE(RayCast(a1, kNorthEast, 0ULL) ==
          Squares({9, 18, 27, 36, 45, 54, 63}));  // b2..h8
  REQUIRE(RayCast(a1, kWest, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(a1, kSouth, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(a1, kNorthWest, 0ULL) == kEmptyBoard);  // would wrap to h1
  REQUIRE(RayCast(a1, kSouthEast, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(a1, kSouthWest, 0ULL) == kEmptyBoard);

  // ── h1 ──
  const Square h1{0, 7};
  REQUIRE(RayCast(h1, kWest, 0ULL) ==
          Squares({6, 5, 4, 3, 2, 1, 0}));  // g1..a1
  REQUIRE(RayCast(h1, kNorth, 0ULL) ==
          Squares({15, 23, 31, 39, 47, 55, 63}));  // h2..h8
  REQUIRE(RayCast(h1, kNorthWest, 0ULL) ==
          Squares({14, 21, 28, 35, 42, 49, 56}));         // g2..a8
  REQUIRE(RayCast(h1, kEast, 0ULL) == kEmptyBoard);       // would wrap to a2
  REQUIRE(RayCast(h1, kNorthEast, 0ULL) == kEmptyBoard);  // would wrap to a3
  REQUIRE(RayCast(h1, kSouth, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(h1, kSouthEast, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(h1, kSouthWest, 0ULL) == kEmptyBoard);

  // ── a8 ──
  const Square a8{7, 0};
  REQUIRE(RayCast(a8, kSouth, 0ULL) ==
          Squares({48, 40, 32, 24, 16, 8, 0}));  // a7..a1
  REQUIRE(RayCast(a8, kEast, 0ULL) ==
          Squares({57, 58, 59, 60, 61, 62, 63}));  // b8..h8
  REQUIRE(RayCast(a8, kSouthEast, 0ULL) ==
          Squares({49, 42, 35, 28, 21, 14, 7}));  // b7..h1
  REQUIRE(RayCast(a8, kNorth, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(a8, kWest, 0ULL) == kEmptyBoard);       // would wrap to h7
  REQUIRE(RayCast(a8, kNorthWest, 0ULL) == kEmptyBoard);  // would wrap to h8
  REQUIRE(RayCast(a8, kNorthEast, 0ULL) == kEmptyBoard);

  // ── h8 ──
  const Square h8{7, 7};
  REQUIRE(RayCast(h8, kSouth, 0ULL) ==
          Squares({55, 47, 39, 31, 23, 15, 7}));  // h7..h1
  REQUIRE(RayCast(h8, kWest, 0ULL) ==
          Squares({62, 61, 60, 59, 58, 57, 56}));  // g8..a8
  REQUIRE(RayCast(h8, kSouthWest, 0ULL) ==
          Squares({54, 45, 36, 27, 18, 9, 0}));  // g7..a1
  REQUIRE(RayCast(h8, kNorth, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(h8, kEast, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(h8, kNorthWest, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(h8, kNorthEast, 0ULL) == kEmptyBoard);
  REQUIRE(RayCast(h8, kSouthEast, 0ULL) == kEmptyBoard);

  // ── e4 (interior square: all eight directions are full-length rays) ──
  const Square e4{3, 4};
  REQUIRE(RayCast(e4, kNorth, 0ULL) == Squares({36, 44, 52, 60}));  // e5..e8
  REQUIRE(RayCast(e4, kSouth, 0ULL) == Squares({20, 12, 4}));       // e3..e1
  REQUIRE(RayCast(e4, kEast, 0ULL) == Squares({29, 30, 31}));       // f4..h4
  REQUIRE(RayCast(e4, kWest, 0ULL) == Squares({27, 26, 25, 24}));   // d4..a4
  REQUIRE(RayCast(e4, kNorthEast, 0ULL) == Squares({37, 46, 55}));  // f5,g6,h7
  REQUIRE(RayCast(e4, kNorthWest, 0ULL) ==
          Squares({35, 42, 49, 56}));  // d5,c6,b7,a8
  REQUIRE(RayCast(e4, kSouthEast, 0ULL) == Squares({21, 14, 7}));  // f3,g2,h1
  REQUIRE(RayCast(e4, kSouthWest, 0ULL) == Squares({19, 10, 1}));  // d3,c2,b1
}
