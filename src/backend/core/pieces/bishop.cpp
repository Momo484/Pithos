#include "bishop.hpp"

Bishop::Bishop(bool is_white) : Piece(is_white, (is_white ? 'B' : 'b')) {}

Bishop::~Bishop() {}

std::vector<BackendMove> Bishop::legal_moves(const Board& board, BackendSquare position) {
  return sliding_moves(board, position, kDirs);
}
