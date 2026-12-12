#include "move_gen/queen_moves.hpp"

#include <bit>
#include <optional>

#include "types/types.hpp"
#include "utils/magic_bitboards.hpp"

namespace move_gen {

// Generates every pseudo-legal queen move for `side`. Same shape as
// generateRookMoves/generateBishopMoves, using getQueenAttacks which OR's the
// two slider tables together — a queen's moves are exactly their union.
void GenerateQueenMoves(const PositionBitboards& pieces, const Mailbox& mailbox,
                        Bitboard friendly, Bitboard enemy, Color side,
                        std::vector<Move>& out) {
  Bitboard queen_bb = pieces[side][Piece::kQueen];
  // Sliders need every blocker, not just the enemies.
  Bitboard occupancy = friendly | enemy;
  while (queen_bb) {
    int index = std::countr_zero(queen_bb);
    Bitboard attacks = magic_bitboards::queen_attacks(index, occupancy);
    attacks &= ~friendly;
    Bitboard captures = attacks & enemy;
    Bitboard moves = attacks & ~enemy;
    Square from = Square::FromIndex(index);
    while (captures) {
      int capture_idx = std::countr_zero(captures);
      Square to = Square::FromIndex(capture_idx);
      out.push_back({side, Piece::kQueen, from, to, mailbox[capture_idx],
                     std::nullopt, false, false, false});
      captures &= captures - 1;
    }

    while (moves) {
      int move_idx = std::countr_zero(moves);
      Square to = Square::FromIndex(move_idx);
      out.push_back({side, Piece::kQueen, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      moves &= moves - 1;
    }

    queen_bb &= queen_bb - 1;
  }
}

}  // namespace move_gen
