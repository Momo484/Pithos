#include "King.hpp"

using namespace std;

King::King(bool is_white) : Piece(is_white, (is_white ? 'K' : 'k')) {}

King::~King() {}

const std::vector<std::pair<int, int>> King::kDirs = {
    {1, 0}, {-1, 0}, {0, 1},  {0, -1},  // Rook dirs
    {1, 1}, {1, -1}, {-1, 1}, {-1, -1}  // Bishop dirs
};

vector<Move> King::legal_moves(const Board& board, Square position) {
  vector<Move> moves;
  // lets first check all the 1 steppers
  for (const auto& dir : kDirs) {
    Square move_to = {position.x + dir.first, position.y + dir.second};

    // first, bound checking
    if (!board.OnBoard(move_to)) {
      continue;
    }

    Piece* target = board.piece_at(move_to);
    if (target == nullptr) {
      // we good to move here pseuo-legally
      moves.push_back(Move(position, move_to, MoveType::kNormal, is_white_));
    } else if (target->is_white() != is_white_) {
      moves.push_back(Move(position, move_to, MoveType::kCapture, is_white_,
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
    Square s1 = {position.x + 1, position.y};
    Square s2 = {position.x + 2, position.y};
    if (!board.piece_at(s1) && !board.piece_at(s2)) {
      moves.push_back(Move(position, s2, MoveType::kCastleKingSide, is_white_));
    }
  }

  if (queen_side) {
    Square s1 = {position.x - 1, position.y};
    Square s2 = {position.x - 2, position.y};
    Square s3 = {position.x - 3, position.y};
    if (!board.piece_at(s1) && !board.piece_at(s2) && !board.piece_at(s3)) {
      moves.push_back(
          Move(position, s2, MoveType::kCastleQueenSide, is_white_));
    }
  }

  return moves;
};
