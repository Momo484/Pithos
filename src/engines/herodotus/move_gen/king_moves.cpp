#include "move_gen/king_moves.hpp"

#include <bit>

#include "types/bitboard.hpp"
#include "types/square.hpp"
#include "utils/bitboard_tables.hpp"

namespace move_gen {

// Generates every pseudo-legal king move for `side`: one-square moves and
// captures from the king attack table, then castling when the rights are set
// and the path is empty. The engine's validation decides legality.
void GenerateKingMoves(const PositionBitboards& pieces, const Mailbox& mailbox,
                       Bitboard friendly, Bitboard enemy, Bitboard all,
                       Color side, const GameState& state,
                       std::vector<Move>& out) {
  bool is_white = side == Color::kWhite;
  Bitboard king_bb = pieces[side][Piece::kKing];
  int from_sq = std::countr_zero(king_bb);
  Square from = Square::FromIndex(from_sq);

  Bitboard king_moves = bitboard_tables::kKingAttacks[from_sq];
  Bitboard friendly_shared = king_moves & friendly;
  king_moves ^= friendly_shared;

  Bitboard open_moves = king_moves & ~enemy;
  Bitboard capture_moves = king_moves & enemy;

  // Let's deal with the quiet moves first.
  while (open_moves) {
    int to_sq = std::countr_zero(open_moves);
    Square to = Square::FromIndex(to_sq);
    Move open_move = {side,         Piece::kKing, from,  to,   std::nullopt,
                      std::nullopt, false,        false, false};
    out.push_back(open_move);
    open_moves &= open_moves - 1;
  }

  // Now the capture moves.
  while (capture_moves) {
    int to_sq = std::countr_zero(capture_moves);
    Square to = Square::FromIndex(to_sq);
    Piece captured = mailbox[to_sq];
    Move capture_move = {side,         Piece::kKing, from,  to,   captured,
                         std::nullopt, false,        false, false};
    out.push_back(capture_move);
    capture_moves &= capture_moves - 1;
  }

  // Now castling: check that the squares between king and rook are empty for
  // each respective side, and that the castling rights are still set. The
  // engine will be responsible for legalising it, and ensuring that the king
  // doesn't move into or through check. Written separately for white and black
  // for now; the two could be combined later.
  if (is_white) {
    if (state.castling_rights & GameState::kWhiteKingsideCastle) {
      Bitboard between =
          bitboard_tables::BetweenSquares(kRank1 & kFileE, kRank1 & kFileH);
      if ((between & all) == 0) {
        out.push_back({side,
                       Piece::kKing,
                       from,
                       {0, 6},
                       std::nullopt,
                       std::nullopt,
                       false,
                       true,
                       false});
      }
    }
    if (state.castling_rights & GameState::kWhiteQueensideCastle) {
      Bitboard between =
          bitboard_tables::BetweenSquares(kRank1 & kFileE, kRank1 & kFileA);
      if ((between & all) == 0) {
        out.push_back({side,
                       Piece::kKing,
                       from,
                       {0, 2},
                       std::nullopt,
                       std::nullopt,
                       false,
                       true,
                       false});
      }
    }
  } else {
    if (state.castling_rights & GameState::kBlackKingsideCastle) {
      Bitboard between =
          bitboard_tables::BetweenSquares(kRank8 & kFileE, kRank8 & kFileH);
      if ((between & all) == 0) {
        out.push_back({side,
                       Piece::kKing,
                       from,
                       {7, 6},
                       std::nullopt,
                       std::nullopt,
                       false,
                       true,
                       false});
      }
    }
    if (state.castling_rights & GameState::kBlackQueensideCastle) {
      Bitboard between =
          bitboard_tables::BetweenSquares(kRank8 & kFileE, kRank8 & kFileA);
      if ((between & all) == 0) {
        out.push_back({side,
                       Piece::kKing,
                       from,
                       {7, 2},
                       std::nullopt,
                       std::nullopt,
                       false,
                       true,
                       false});
      }
    }
  }
}
}  // namespace move_gen
