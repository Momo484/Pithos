#include "move_gen/bishop_moves.hpp"

#include <bit>
#include <optional>

#include "types/types.hpp"
#include "utils/magic_bitboards.hpp"

namespace move_gen {

// Generates every pseudo-legal bishop move for `side`. For each bishop: ask
// the magic bitboard tables for its diagonal attacks against the full
// occupancy, drop friendly squares, then emit captures (with the piece from
// `mailbox`) and quiet moves as separate lists.
void GenerateBishopMoves(const PositionBitboards& pieces,
                         const Mailbox& mailbox, Bitboard friendly,
                         Bitboard enemy, Color side, std::vector<Move>& out) {
  Bitboard bishop_bb = pieces[side][Piece::kBishop];
  // Sliders need every blocker, not just the enemies.
  Bitboard occupancy = friendly | enemy;
  while (bishop_bb) {
    int index = std::countr_zero(bishop_bb);
    Bitboard attacks = magic_bitboards::bishop_attacks(index, occupancy);
    attacks &= ~friendly;
    Bitboard captures = attacks & enemy;
    Bitboard moves = attacks & ~enemy;
    Square from = Square::FromIndex(index);
    while (captures) {
      int capture_idx = std::countr_zero(captures);
      Square to = Square::FromIndex(capture_idx);
      out.push_back({side, Piece::kBishop, from, to, mailbox[capture_idx],
                     std::nullopt, false, false, false});
      captures &= captures - 1;
    }

    while (moves) {
      int move_idx = std::countr_zero(moves);
      Square to = Square::FromIndex(move_idx);
      out.push_back({side, Piece::kBishop, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      moves &= moves - 1;
    }

    bishop_bb &= bishop_bb - 1;
  }
}

}  // namespace move_gen
