#pragma once
#include "square.hpp"

enum class BackendMoveType {
  kNormal,
  kCapture,
  kDoublePawnPush,
  kEnPassant,
  kCastleKingSide,
  kCastleQueenSide,
  // promotion deals with promotionCaptures
  kPromotion,
};

class BackendMove {
private:
  BackendSquare from_;
  BackendSquare to_;
  BackendMoveType type_;
  char captured_piece_symbol_ = 0;
  char promotion_piece_ = 'q';  // only used for Promotion
  bool is_white_;

public:
  BackendMove(BackendSquare from, BackendSquare to, BackendMoveType type, bool is_white);
  BackendMove(BackendSquare from, BackendSquare to, BackendMoveType type, bool is_white,
       char captured_piece_symbol, char promotion_piece);

  BackendSquare from() const;
  BackendSquare to() const;
  bool is_white() const;
  BackendMoveType type() const;
  char captured_piece_symbol() const;
  char promotion_piece() const;
};
