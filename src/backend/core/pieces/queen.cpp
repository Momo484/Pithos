#include "queen.hpp"

Queen::Queen(bool is_white) : Piece(is_white, (is_white ? 'Q' : 'q')) {}

Queen::~Queen() {}

std::vector<BackendMove> Queen::legal_moves(const Board& board, BackendSquare position) {
  return sliding_moves(board, position, kDirs);
}
