#pragma once

#include <array>

#include "bitboard.hpp"
#include "square.hpp"

// Core enums and container aliases used across the engine.

enum Piece {
  kPawn = 0,
  kKnight = 1,
  kBishop = 2,
  kRook = 3,
  kQueen = 4,
  kKing = 5,
  kNumPieces = 6
};

enum Color { kWhite = 0, kBlack = 1, kNumColors = 2 };

// One bitboard per piece type.
using PieceBitboards = std::array<Bitboard, Piece::kNumPieces>;

// One set of piece bitboards per colour.
using PositionBitboards = std::array<PieceBitboards, Color::kNumColors>;

// Square index -> piece type; NUM_PIECES means the square is empty.
using Mailbox = std::array<Piece, Square::kNumSquares>;
