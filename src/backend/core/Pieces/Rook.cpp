#include "Rook.hpp"

using namespace std;

Rook::Rook(bool is_white) : Piece(is_white, (is_white ? 'R' : 'r')) {}

Rook::~Rook() {}

const std::vector<std::pair<int, int>> Rook::kDirs = {
    {1, 0}, {-1, 0}, {0, 1}, {0, -1}};

vector<Move> Rook::legal_moves(const Board& board, Square position) {
  // for each direction keep moving that way until the first move that
  // is not legal, we leave castelling logic to the king.

  return sliding_moves(board, position, kDirs);
}
