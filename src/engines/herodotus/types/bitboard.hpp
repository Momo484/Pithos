#pragma once

#include <array>
#include <cstdint>

// Bitboard: 64 bits, one per square (bit index = rank * 8 + file).
// Rank 0 is rank 1 (bits 0-7: a1-h1) up to rank 7 (bits 56-63: a8-h8);
// within a rank, files run a (lowest bit) to h (highest bit).

using Bitboard = uint64_t;

constexpr Bitboard kEmptyBoard = 0x0000000000000000ULL;
constexpr Bitboard kFullBoard = 0xFFFFFFFFFFFFFFFFULL;

// Rank masks: one row each.
constexpr Bitboard kRank1 = 0x00000000000000FFULL;
constexpr Bitboard kRank2 = 0x000000000000FF00ULL;
constexpr Bitboard kRank3 = 0x0000000000FF0000ULL;
constexpr Bitboard kRank4 = 0x00000000FF000000ULL;
constexpr Bitboard kRank5 = 0x000000FF00000000ULL;
constexpr Bitboard kRank6 = 0x0000FF0000000000ULL;
constexpr Bitboard kRank7 = 0x00FF000000000000ULL;
constexpr Bitboard kRank8 = 0xFF00000000000000ULL;

constexpr std::array<Bitboard, 8> kRanks = {kRank1, kRank2, kRank3, kRank4,
                                            kRank5, kRank6, kRank7, kRank8};

// File masks: one column each.
constexpr Bitboard kFileA = 0x0101010101010101ULL;
constexpr Bitboard kFileB = 0x0202020202020202ULL;
constexpr Bitboard kFileC = 0x0404040404040404ULL;
constexpr Bitboard kFileD = 0x0808080808080808ULL;
constexpr Bitboard kFileE = 0x1010101010101010ULL;
constexpr Bitboard kFileF = 0x2020202020202020ULL;
constexpr Bitboard kFileG = 0x4040404040404040ULL;
constexpr Bitboard kFileH = 0x8080808080808080ULL;

constexpr std::array<Bitboard, 8> kFiles = {kFileA, kFileB, kFileC, kFileD,
                                            kFileE, kFileF, kFileG, kFileH};
