#include "bishop.hpp"

Bishop::Bishop(bool is_white) : Piece(is_white, (is_white ? 'B' : 'b')) {}

Bishop::~Bishop() {}

std::vector<Move> Bishop::legal_moves(const Board& board, Square position) {
  return sliding_moves(board, position, kDirs);
}
