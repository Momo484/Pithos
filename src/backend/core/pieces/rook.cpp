#include "rook.hpp"

Rook::Rook(bool is_white) : Piece(is_white, (is_white ? 'R' : 'r')) {}

Rook::~Rook() {}

std::vector<BackendMove> Rook::legal_moves(const Board& board, BackendSquare position) {
  // for each direction keep moving that way until the first move that
  // is not legal, we leave castling logic to the king.

  return sliding_moves(board, position, kDirs);
}
