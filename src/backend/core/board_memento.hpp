#pragma once
#include "move.hpp"
#include "square.hpp"

struct CastlingRights {
  bool white_king_side = true;
  bool white_queen_side = true;
  bool black_king_side = true;
  bool black_queen_side = true;
};

// Everything needed to fully reverse one makeBackendMove call.
// Board owns these on its internal stack — nothing outside Board sees them.
struct BoardMemento {
  BackendMove move;
  BackendSquare prev_ep_target;
  CastlingRights prev_castling;
  int half_move_clock;
  // No captured piece pointer needed — we reconstruct from capturedPieceSymbol
};
