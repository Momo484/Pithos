#include "Bishop.hpp"

using namespace std;

Bishop::Bishop(bool is_white) : Piece(is_white, (is_white ? 'B' : 'b')) {}

Bishop::~Bishop() {}

const std::vector<std::pair<int, int>> Bishop::kDirs = {
    {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};

vector<Move> Bishop::legal_moves(const Board& board, Square position) {
  return sliding_moves(board, position, kDirs);
}
