#include "movegen/RookMoves.hpp"

#include <optional>

#include "types/Types.hpp"
#include "utils/MagicBitboards.hpp"

namespace MoveGen {

// Generates every pseudo-legal rook move for `side`. Same shape as
// generateBishopMoves, just against the rook attack tables (ranks and files)
// instead of the diagonals.
void generateRookMoves(const PositionBitboards& pieces, const Mailbox& mailbox,
                       Bitboard friendly, Bitboard enemy, Color side,
                       std::vector<Move>& out) {
  Bitboard rookBB = pieces[side][Piece::ROOK];
  // Sliders need every blocker, not just the enemies.
  Bitboard occupancy = friendly | enemy;
  while (rookBB) {
    int index = __builtin_ctzll(rookBB);
    Bitboard attacks = MagicBitboards::getRookAttacks(index, occupancy);
    attacks &= ~friendly;
    Bitboard captures = attacks & enemy;
    Bitboard moves = attacks & ~enemy;
    Square from = Square::fromIndex(index);
    while (captures) {
      int captureIdx = __builtin_ctzll(captures);
      Square to = Square::fromIndex(captureIdx);
      out.push_back({side, Piece::ROOK, from, to, mailbox[captureIdx],
                     std::nullopt, false, false, false});
      captures &= captures - 1;
    }

    while (moves) {
      int moveIdx = __builtin_ctzll(moves);
      Square to = Square::fromIndex(moveIdx);
      out.push_back({side, Piece::ROOK, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      moves &= moves - 1;
    }

    rookBB &= rookBB - 1;
  }
}

}  // namespace MoveGen
