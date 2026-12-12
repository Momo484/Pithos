#include "Move.hpp"

// Constructor 1: Building a move from coordinates
Move::Move(Square from_square, Square to_square, MoveType type, bool is_white)
    : from_(from_square), to_(to_square), type_(type), is_white_(is_white) {}

Move::Move(Square from_square, Square to_square, MoveType type, bool is_white,
           char captured_piece_symbol, char promotion_piece)
    : from_(from_square),
      to_(to_square),
      type_(type),
      is_white_(is_white),
      captured_piece_symbol_(captured_piece_symbol),
      promotion_piece_(promotion_piece) {}

// Getters
Square Move::from() const { return from_; }

Square Move::to() const { return to_; }

bool Move::is_white() const { return is_white_; }

MoveType Move::type() const { return type_; }

char Move::captured_piece_symbol() const { return captured_piece_symbol_; }

char Move::promotion_piece() const { return promotion_piece_; }
