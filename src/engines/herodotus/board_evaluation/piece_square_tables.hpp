#pragma once

// Piece-square tables (MG) adapted from "Simplified Evaluation Function"
// https://chessprogramming.org/Simplified_Evaluation_Function
// (CC BY-SA 3.0, chessprogramming.org contributors)

#include <array>

#include "../types/types.hpp"

namespace piece_square_tables {

// White-oriented middlegame piece-square tables, indexed by square index
// (sq = rank * 8 + file, 0 = a1 ... 63 = h8, rank 0 = rank 1).
inline constexpr std::array<int, 64> kPawnMg = {
    // clang-format off
     0,  0,  0,  0,  0,  0,  0,  0, // rank 1
     5, 10, 10,-20,-20, 10, 10,  5, // rank 2
     5, -5,-10,  0,  0,-10, -5,  5, // rank 3
     0,  0,  0, 20, 20,  0,  0,  0, // rank 4
     5,  5, 10, 25, 25, 10,  5,  5, // rank 5
    10, 10, 20, 30, 30, 20, 10, 10, // rank 6
    50, 50, 50, 50, 50, 50, 50, 50, // rank 7
     0,  0,  0,  0,  0,  0,  0,  0, // rank 8
    // clang-format on
};

inline constexpr std::array<int, 64> kPawnEg = {
    // clang-format off
     0,  0,  0,  0,  0,  0,  0,  0, // rank 1
     0,  0,  0,  0,  0,  0,  0,  0, // rank 2
     5,  5,  5,  5,  5,  5,  5,  5, // rank 3
    15, 15, 15, 15, 15, 15, 15, 15, // rank 4
    30, 30, 30, 30, 30, 30, 30, 30, // rank 5
    50, 50, 50, 50, 50, 50, 50, 50, // rank 6
    80, 80, 80, 80, 80, 80, 80, 80, // rank 7
     0,  0,  0,  0,  0,  0,  0,  0, // rank 8
    // clang-format on
};

inline constexpr std::array<int, 64> kKnightMg = {
    // clang-format off
    -50,-40,-30,-30,-30,-30,-40,-50, // rank 1
    -40,-20,  0,  5,  5,  0,-20,-40, // rank 2
    -30,  5, 10, 15, 15, 10,  5,-30, // rank 3
    -30,  0, 15, 20, 20, 15,  0,-30, // rank 4
    -30,  5, 15, 20, 20, 15,  5,-30, // rank 5
    -30,  0, 10, 15, 15, 10,  0,-30, // rank 6
    -40,-20,  0,  0,  0,  0,-20,-40, // rank 7
    -50,-40,-30,-30,-30,-30,-40,-50, // rank 8
    // clang-format on
};

inline constexpr std::array<int, 64> kBishopMg = {
    // clang-format off
    -20,-10,-10,-10,-10,-10,-10,-20, // rank 1
    -10,  5,  0,  0,  0,  0,  5,-10, // rank 2
    -10, 10, 10, 10, 10, 10, 10,-10, // rank 3
    -10,  0, 10, 10, 10, 10,  0,-10, // rank 4
    -10,  5,  5, 10, 10,  5,  5,-10, // rank 5
    -10,  0,  5, 10, 10,  5,  0,-10, // rank 6
    -10,  0,  0,  0,  0,  0,  0,-10, // rank 7
    -20,-10,-10,-10,-10,-10,-10,-20, // rank 8
    // clang-format on
};

inline constexpr std::array<int, 64> kRookMg = {
    // clang-format off
     0,  0,  0,  5,  5,  0,  0,  0, // rank 1
    -5,  0,  0,  0,  0,  0,  0, -5, // rank 2
    -5,  0,  0,  0,  0,  0,  0, -5, // rank 3
    -5,  0,  0,  0,  0,  0,  0, -5, // rank 4
    -5,  0,  0,  0,  0,  0,  0, -5, // rank 5
    -5,  0,  0,  0,  0,  0,  0, -5, // rank 6
     5, 10, 10, 10, 10, 10, 10,  5, // rank 7
     0,  0,  0,  0,  0,  0,  0,  0, // rank 8
    // clang-format on
};

inline constexpr std::array<int, 64> kQueenMg = {
    // clang-format off
    -20,-10,-10, -5, -5,-10,-10,-20, // rank 1
    -10,  0,  5,  0,  0,  0,  0,-10, // rank 2
    -10,  5,  5,  5,  5,  5,  0,-10, // rank 3
      0,  0,  5,  5,  5,  5,  0, -5, // rank 4
     -5,  0,  5,  5,  5,  5,  0, -5, // rank 5
    -10,  0,  5,  5,  5,  5,  0,-10, // rank 6
    -10,  0,  0,  0,  0,  0,  0,-10, // rank 7
    -20,-10,-10, -5, -5,-10,-10,-20, // rank 8
    // clang-format on
};

inline constexpr std::array<int, 64> kKingMg = {
    // clang-format off
     20, 30, 10,  0,  0, 10, 30, 20, // rank 1
     20, 20,  0,  0,  0,  0, 20, 20, // rank 2
    -10,-20,-20,-20,-20,-20,-20,-10, // rank 3
    -20,-30,-30,-40,-40,-30,-30,-20, // rank 4
    -30,-40,-40,-50,-50,-40,-40,-30, // rank 5
    -30,-40,-40,-50,-50,-40,-40,-30, // rank 6
    -30,-40,-40,-50,-50,-40,-40,-30, // rank 7
    -30,-40,-40,-50,-50,-40,-40,-30, // rank 8
    // clang-format on
};

inline constexpr std::array<int, 64> kKingEg = {
    // clang-format off
    -50,-30,-30,-30,-30,-30,-30,-50, // rank 1
    -30,-30,  0,  0,  0,  0,-30,-30, // rank 2
    -30,-10, 20, 30, 30, 20,-10,-30, // rank 3
    -30,-10, 30, 40, 40, 30,-10,-30, // rank 4
    -30,-10, 30, 40, 40, 30,-10,-30, // rank 5
    -30,-10, 20, 30, 30, 20,-10,-30, // rank 6
    -30,-20,-10,  0,  0,-10,-20,-30, // rank 7
    -50,-40,-30,-20,-20,-30,-40,-50, // rank 8
    // clang-format on
};

// Vertically mirror a square index (a1<->a8) for black's perspective.
inline constexpr int MirrorSquareIndex(int sq_index) { return sq_index ^ 56; }

// White-oriented  table for the given piece type.
inline constexpr const std::array<int, 64>& PSTable(Piece piece, bool is_endgame) {
  switch (piece) {
    case Piece::kPawn:
      return is_endgame ? kPawnEg : kPawnMg;
    case Piece::kKnight:
      return kKnightMg;
    case Piece::kBishop:
      return kBishopMg;
    case Piece::kRook:
      return kRookMg;
    case Piece::kQueen:
      return kQueenMg;
    case Piece::kKing:
    default:
      return is_endgame ? kKingEg : kKingMg;
  }
}

// Middlegame piece-square value as a color-perspective contribution:
inline constexpr int PSValue(Piece piece, Color color, int sq_index, bool is_endgame) {
  const int value = PSTable(
      piece, is_endgame)[(color == Color::kWhite) ? sq_index : MirrorSquareIndex(sq_index)];
  return value;
}

}  // namespace piece_square_tables
