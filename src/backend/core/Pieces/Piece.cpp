#include "Piece.hpp"

#include "../Board.hpp"

using namespace std;

// Constructor implementation using a C++ "Initializer List"
Piece::Piece(bool white, char sym) : is_white_(white), symbol_(sym) {}

// Destructor implementation
Piece::~Piece() {}

std::vector<Move> Piece::sliding_moves(
    const Board& board, Square position,
    const std::vector<std::pair<int, int>>& dirs) const {
  std::vector<Move> moves;

  for (const auto& dir : dirs) {
    Square move_to = position;
    while (true) {
      move_to.x += dir.first;
      move_to.y += dir.second;

      if (!board.OnBoard(move_to)) {
        break;
      }

      Piece* target = board.piece_at(move_to);

      if (target != nullptr && is_white_ == target->is_white()) {
        break;
      }

      if (target != nullptr) {
        moves.push_back(Move(position, move_to, MoveType::kCapture, is_white_,
                             target->symbol(), ' '));
        break;
      } else {
        moves.push_back(Move(position, move_to, MoveType::kNormal, is_white_));
      }
    }
  }
  return moves;
}

// Getters
char Piece::symbol() const { return symbol_; }

bool Piece::is_white() const { return is_white_; }
