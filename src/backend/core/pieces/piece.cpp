#include "piece.hpp"

#include "../board.hpp"

// Constructor implementation using a C++ "Initializer List"
Piece::Piece(bool white, char sym) : is_white_(white), symbol_(sym) {}

// Destructor implementation
Piece::~Piece() {}

std::vector<BackendMove> Piece::sliding_moves(
    const Board& board, BackendSquare position,
    std::span<const std::pair<int, int>> dirs) const {
  std::vector<BackendMove> moves;

  for (const auto& dir : dirs) {
    BackendSquare move_to = position;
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
        moves.push_back(BackendMove(position, move_to, BackendMoveType::kCapture, is_white_,
                             target->symbol(), ' '));
        break;
      } else {
        moves.push_back(BackendMove(position, move_to, BackendMoveType::kNormal, is_white_));
      }
    }
  }
  return moves;
}

// Getters
char Piece::symbol() const { return symbol_; }

bool Piece::is_white() const { return is_white_; }
