#include "king.hpp"

King::King(bool is_white) : Piece(is_white, (is_white ? 'K' : 'k')) {}

King::~King() {}

std::vector<BackendMove> King::legal_moves(const Board& board, BackendSquare position) {
  std::vector<BackendMove> moves;
  // lets first check all the 1 steppers
  for (const auto& dir : kDirs) {
    BackendSquare move_to = {position.x + dir.first, position.y + dir.second};

    // first, bound checking
    if (!board.OnBoard(move_to)) {
      continue;
    }

    Piece* target = board.piece_at(move_to);
    if (target == nullptr) {
      // we good to move here pseudo-legally
      moves.push_back(BackendMove(position, move_to, BackendMoveType::kNormal, is_white_));
    } else if (target->is_white() != is_white_) {
      moves.push_back(BackendMove(position, move_to, BackendMoveType::kCapture, is_white_,
                           target->symbol(), ' '));
    }
    // otherwise, we can't make this move.
  }

  // now lets check if we may castle

  // Castling — board is the single source of truth for rights
  CastlingRights rights = board.castling_rights();
  bool king_side = is_white_ ? rights.white_king_side : rights.black_king_side;
  bool queen_side =
      is_white_ ? rights.white_queen_side : rights.black_queen_side;

  if (king_side) {
    BackendSquare s1 = {position.x + 1, position.y};
    BackendSquare s2 = {position.x + 2, position.y};
    if (!board.piece_at(s1) && !board.piece_at(s2)) {
      moves.push_back(BackendMove(position, s2, BackendMoveType::kCastleKingSide, is_white_));
    }
  }

  if (queen_side) {
    BackendSquare s1 = {position.x - 1, position.y};
    BackendSquare s2 = {position.x - 2, position.y};
    BackendSquare s3 = {position.x - 3, position.y};
    if (!board.piece_at(s1) && !board.piece_at(s2) && !board.piece_at(s3)) {
      moves.push_back(
          BackendMove(position, s2, BackendMoveType::kCastleQueenSide, is_white_));
    }
  }

  return moves;
};
