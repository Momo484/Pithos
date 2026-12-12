#include "knight.hpp"

using namespace std;

// h for horsey!! :(( no allowed -> n for knight?
Knight::Knight(bool white) : Piece(white, (white ? 'N' : 'n')) {}

Knight::~Knight() {
  // idk what a destructor is meant to look like yet.
}

const std::vector<std::pair<int, int>> Knight::kMoveOffsets = {
    {2, 1}, {2, -1}, {-2, 1}, {-2, -1}, {1, 2}, {1, -2}, {-1, 2}, {-1, -2}};

// remember this detects pseudo legal moves, larger scales checks, like checking
// pins, and checks are determined by the board.
vector<Move> Knight::legal_moves(const Board& board, Square position) {
  vector<Move> moves;

  for (const auto& offset : kMoveOffsets) {
    // we check every move offset using L rule from the starting square
    Square move_to = {position.x + offset.first, position.y + offset.second};
    // first we check if it is bounds
    if (!board.OnBoard(move_to)) {
      // just skip this possibility.
      continue;
    }
    // now we check if the square we moving to is friendly
    Piece* target = board.piece_at(move_to);
    if (target != nullptr && is_white_ == target->is_white()) {
      // the peice is same colour, cant move there
      continue;
    }
    // no we just check if it was a capture
    if (target != nullptr) {
      // it is a capture
      moves.push_back(Move(position, move_to, MoveType::kCapture, is_white_,
                           target->symbol(), ' '));
    } else {
      // its a normal psuedo legal move.
      moves.push_back(Move(position, move_to, MoveType::kNormal, is_white_));
    }
  }

  return moves;
}
