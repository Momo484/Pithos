#include "move_gen/rook_moves.hpp"

#include <bit>
#include <optional>

#include "types/types.hpp"
#include "utils/magic_bitboards.hpp"

namespace move_gen {

// Generates every pseudo-legal rook move for `side`. Same shape as
// GenerateBishopMoves, just against the rook attack tables (ranks and files)
// instead of the diagonals.
void GenerateRookMoves(const PositionBitboards& pieces, const Mailbox& mailbox,
                       Bitboard friendly, Bitboard enemy, Color side,
                       std::vector<Move>& out) {
  Bitboard rook_bb = pieces[side][Piece::kRook];
  // Sliders need every blocker, not just the enemies.
  Bitboard occupancy = friendly | enemy;
  while (rook_bb) {
    int index = std::countr_zero(rook_bb);
    Bitboard attacks = magic_bitboards::rook_attacks(index, occupancy);
    attacks &= ~friendly;
    Bitboard captures = attacks & enemy;
    Bitboard moves = attacks & ~enemy;
    Square from = Square::FromIndex(index);
    while (captures) {
      int capture_idx = std::countr_zero(captures);
      Square to = Square::FromIndex(capture_idx);
      out.push_back({side, Piece::kRook, from, to, mailbox[capture_idx],
                     std::nullopt, false, false, false});
      captures &= captures - 1;
    }

    while (moves) {
      int move_idx = std::countr_zero(moves);
      Square to = Square::FromIndex(move_idx);
      out.push_back({side, Piece::kRook, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      moves &= moves - 1;
    }

    rook_bb &= rook_bb - 1;
  }
}

}  // namespace move_gen
