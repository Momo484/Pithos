#pragma once

#include <cstdint>
#include <functional>

#include "Bitboard.hpp"

// A square on the 8x8 board: rank (row, 0-7 = ranks 1-8) and file (column,
// 0-7 = files a-h).
struct Square {
  std::uint8_t rank;
  std::uint8_t file;

  constexpr bool is_valid() const {
    return rank >= 0 && rank < 8 && file >= 0 && file < 8;
  }

  constexpr bool operator==(const Square& other) const {
    return (this->rank == other.rank && this->file == other.file);
  }

  constexpr bool operator!=(const Square& other) const {
    return !(*this == other);
  }

  // Bitboard with only this square's bit set (0 if the square is invalid).
  constexpr Bitboard SquareToU64() const {
    if (!is_valid()) {
      return 0;
    }
    int index = (rank << 3) | file;
    return 1ULL << index;
  }

  constexpr int SquareToIndex() const {
    if (!is_valid()) {
      return 0;
    }
    return (rank << 3) | file;
  }

  // Square at a linear bit index [0, 63].
  static constexpr Square FromIndex(int index) {
    return {static_cast<std::uint8_t>(index >> 3),
            static_cast<std::uint8_t>(index & 7)};
  }

  // Square of the lowest set bit (undefined for an empty bitboard).
  static constexpr Square FromIndex(Bitboard bitboard) {
    return Square::FromIndex(__builtin_ctzll(bitboard));
  }

  const static int kNumSquares = 64;
};

// Hash functor so Square can be used in unordered containers.
struct SquareHash {
  std::size_t operator()(const Square& s) const {
    std::size_t h1 = std::hash<int>{}(s.rank);
    std::size_t h2 = std::hash<int>{}(s.file);
    return h1 ^ (h2 + 0x9e3778b9 + (h1 << 6) + (h1 >> 2));
  }
};
