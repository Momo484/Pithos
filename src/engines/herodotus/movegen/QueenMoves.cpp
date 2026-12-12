#include "movegen/QueenMoves.hpp"

#include <optional>

#include "types/Types.hpp"
#include "utils/MagicBitboards.hpp"

namespace MoveGen {

// Generates every pseudo-legal queen move for `side`. Same shape as
// generateRookMoves/generateBishopMoves, using getQueenAttacks which OR's the
// two slider tables together — a queen's moves are exactly their union.
void generateQueenMoves(const PositionBitboards& pieces, const Mailbox& mailbox,
                        Bitboard friendly, Bitboard enemy, Color side,
                        std::vector<Move>& out) {
  Bitboard queenBB = pieces[side][Piece::QUEEN];
  // Sliders need every blocker, not just the enemies.
  Bitboard occupancy = friendly | enemy;
  while (queenBB) {
    int index = __builtin_ctzll(queenBB);
    Bitboard attacks = MagicBitboards::getQueenAttacks(index, occupancy);
    attacks &= ~friendly;
    Bitboard captures = attacks & enemy;
    Bitboard moves = attacks & ~enemy;
    Square from = Square::fromIndex(index);
    while (captures) {
      int captureIdx = __builtin_ctzll(captures);
      Square to = Square::fromIndex(captureIdx);
      out.push_back({side, Piece::QUEEN, from, to, mailbox[captureIdx],
                     std::nullopt, false, false, false});
      captures &= captures - 1;
    }

    while (moves) {
      int moveIdx = __builtin_ctzll(moves);
      Square to = Square::fromIndex(moveIdx);
      out.push_back({side, Piece::QUEEN, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      moves &= moves - 1;
    }

    queenBB &= queenBB - 1;
  }
}

}  // namespace MoveGen
