#pragma once
#include "Square.hpp"

enum class MoveType {
  kNormal,
  kCapture,
  kDoublePawnPush,
  kEnPassant,
  kCastleKingSide,
  kCastleQueenSide,
  // promotion deals with promotionCaptures
  kPromotion,
};

class Move {
private:
  Square from_;
  Square to_;
  MoveType type_;
  char captured_piece_symbol_ = 0;
  char promotion_piece_ = 'q';  // only used for Promotion
  bool is_white_;

public:
  Move(Square from, Square to, MoveType type, bool is_white);
  Move(Square from, Square to, MoveType type, bool is_white,
       char captured_piece_symbol, char promotion_piece);

  Square from() const;
  Square to() const;
  bool is_white() const;
  MoveType type() const;
  char captured_piece_symbol() const;
  char promotion_piece() const;
};
