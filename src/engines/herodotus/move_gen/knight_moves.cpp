#include "move_gen/knight_moves.hpp"

#include <bit>

#include "types/bitboard.hpp"
#include "utils/bitboard_tables.hpp"

namespace move_gen {

// Generates every pseudo-legal knight move for `side`. For each knight: look
// up its attack table, drop friendly squares, then emit the captures (with the
// piece from `mailbox`) and quiet moves as separate lists.
void GenerateKnightMoves(const PositionBitboards& pieces,
                         const Mailbox& mailbox, Bitboard friendly,
                         Bitboard enemy, Color side, std::vector<Move>& out) {
  Bitboard knight_bb = pieces[side][Piece::kKnight];
  while (knight_bb) {
    int index = std::countr_zero(knight_bb);
    // Every square this knight can attack, straight from the precomputed table.
    Bitboard attacks = bitboard_tables::kKnightAttacks[index];
    attacks &= ~friendly;
    Bitboard captures = attacks & enemy;
    Bitboard moves = attacks & ~enemy;
    Square from = Square::FromIndex(index);
    while (captures) {
      int capture_idx = std::countr_zero(captures);
      Square to = Square::FromIndex(capture_idx);
      out.push_back({side, Piece::kKnight, from, to, mailbox[capture_idx],
                     std::nullopt, false, false, false});

      captures &= captures - 1;
    }
    while (moves) {
      int move_idx = std::countr_zero(moves);
      Square to = Square::FromIndex(move_idx);
      out.push_back({side, Piece::kKnight, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      moves &= moves - 1;
    }

    knight_bb &= knight_bb - 1;
  }
}

}  // namespace move_gen
