#include "knight.hpp"

// h for horsey!! :(( no allowed -> n for knight?
Knight::Knight(bool white) : Piece(white, (white ? 'N' : 'n')) {}

Knight::~Knight() {
  // idk what a destructor is meant to look like yet.
}

// remember this detects pseudo legal moves, larger scales checks, like checking
// pins, and checks are determined by the board.
std::vector<BackendMove> Knight::legal_moves(const Board& board, BackendSquare position) {
  std::vector<BackendMove> moves;

  for (const auto& offset : kBackendMoveOffsets) {
    // we check every move offset using L rule from the starting square
    BackendSquare move_to = {position.x + offset.first, position.y + offset.second};
    // first we check if it is bounds
    if (!board.OnBoard(move_to)) {
      // just skip this possibility.
      continue;
    }
    // now we check if the square we moving to is friendly
    Piece* target = board.piece_at(move_to);
    if (target != nullptr && is_white_ == target->is_white()) {
      // the piece is same colour, cant move there
      continue;
    }
    // no we just check if it was a capture
    if (target != nullptr) {
      // it is a capture
      moves.push_back(BackendMove(position, move_to, BackendMoveType::kCapture, is_white_,
                           target->symbol(), ' '));
    } else {
      // its a normal psuedo legal move.
      moves.push_back(BackendMove(position, move_to, BackendMoveType::kNormal, is_white_));
    }
  }

  return moves;
}
