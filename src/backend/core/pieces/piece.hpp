#pragma once
#include <span>
#include <utility>
#include <vector>

#include "../board.hpp"
#include "../move.hpp"    // Needs this for the legal_moves return type
#include "../square.hpp"  // Now Piece knows what a BackendSquare is

// Forward declaration: we promise the compiler that 'Board' exists elsewhere.
// This prevents circular dependency errors when Piece and Board look at each
// other.
class Board;

class Piece {
protected:
  bool is_white_;
  char
      symbol_;  // e.g., 'P' for Pawn, 'R' for Rook, uppercase for white pieces.

  /**
   * @brief Generates the list of sliding moves ray case in the given
   * directions, checking for pieces in the way, this is re-used in the Rook,
   * Bishop and Queen Pieces
   * @return A list of pseudo-legal moves in the given directions.
   */
  std::vector<BackendMove> sliding_moves(
      const Board& board, BackendSquare position,
      std::span<const std::pair<int, int>> dirs) const;

public:
  // Constructor
  Piece(bool white, char sym);

  virtual ~Piece();

  char symbol() const;
  bool is_white() const;

  /**
   * @brief Generates a naive list of pseudo-legal moves for the chess piece,
   * the list of moves generated ensure that the piece moves in a legal movement
   * pattern, and does not traverse over other pieces for ray cast movement
   * pieces, however they do not consider if the move put their King in Check,
   * making them pseudo-legal.
   * @param position The position of this piece on the board
   * @return A list of pseudo-legal BackendMove objects.
   */
  virtual std::vector<BackendMove> legal_moves(const Board& board,
                                        BackendSquare position) = 0;
};
