#include "move.hpp"

// Constructor 1: Building a move from coordinates
BackendMove::BackendMove(BackendSquare from_square, BackendSquare to_square, BackendMoveType type, bool is_white)
    : from_(from_square), to_(to_square), type_(type), is_white_(is_white) {}

BackendMove::BackendMove(BackendSquare from_square, BackendSquare to_square, BackendMoveType type, bool is_white,
           char captured_piece_symbol, char promotion_piece)
    : from_(from_square),
      to_(to_square),
      type_(type),
      is_white_(is_white),
      captured_piece_symbol_(captured_piece_symbol),
      promotion_piece_(promotion_piece) {}

// Getters
BackendSquare BackendMove::from() const { return from_; }

BackendSquare BackendMove::to() const { return to_; }

bool BackendMove::is_white() const { return is_white_; }

BackendMoveType BackendMove::type() const { return type_; }

char BackendMove::captured_piece_symbol() const { return captured_piece_symbol_; }

char BackendMove::promotion_piece() const { return promotion_piece_; }
