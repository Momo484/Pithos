#include "queen.hpp"

using namespace std;

Queen::Queen(bool is_white) : Piece(is_white, (is_white ? 'Q' : 'q')) {}

Queen::~Queen() {}

const std::vector<std::pair<int, int>> Queen::kDirs = {
    {1, 0}, {-1, 0}, {0, 1},  {0, -1},  // Rook dirs
    {1, 1}, {1, -1}, {-1, 1}, {-1, -1}  // Bishop dirs
};

vector<Move> Queen::legal_moves(const Board& board, Square position) {
  return sliding_moves(board, position, kDirs);
}
