#include "queen.hpp"

Queen::Queen(bool is_white) : Piece(is_white, (is_white ? 'Q' : 'q')) {}

Queen::~Queen() {}

std::vector<Move> Queen::legal_moves(const Board& board, Square position) {
  return sliding_moves(board, position, kDirs);
}
