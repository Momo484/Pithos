#pragma once

#include <cstdint>
#include <optional>

#include "square.hpp"
#include "types.hpp"

// Position state that can't be derived from piece locations alone.
struct GameState {
  // Side to move.
  Color active_color = Color::kWhite;

  // Castling rights bitmask (1 = right still available):
  // bit 0 white kingside, bit 1 white queenside, bit 2 black kingside,
  // bit 3 black queenside.
  enum CastleBit : uint8_t {
    kWhiteKingsideCastle = 0x1,
    kWhiteQueensideCastle = 0x2,
    kBlackKingsideCastle = 0x4,
    kBlackQueensideCastle = 0x8,
  };

  uint8_t castling_rights = 0b00001111;

  // Plies since the last capture or pawn move (draw at 100, the 50-move rule).
  int half_move_clock = 0;

  // Full move number from 1, incremented after Black's moves.
  int full_move_number = 1;

  // En passant capture target (the square behind a pawn that just pushed two),
  // if one is available this ply.
  std::optional<Square> en_passant = std::nullopt;
};
