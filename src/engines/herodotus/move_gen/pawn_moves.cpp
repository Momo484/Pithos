#include "move_gen/pawn_moves.hpp"

#include <bit>

#include "types/move.hpp"
#include "types/square.hpp"

namespace move_gen {

// Generates every pseudo-legal pawn move for `side`: pushes, captures,
// promotions and en passant. The logic is written out twice, once per colour,
// since pawn direction depends on which colour is moving.
void GeneratePawnMoves(const PositionBitboards& pieces, const Mailbox& mailbox,
                       Bitboard friendly, Bitboard enemy, Bitboard all,
                       Color side, const GameState& state,
                       std::vector<Move>& out) {
  bool is_white = side == Color::kWhite;
  Bitboard empty = ~all;

  // Shared lambda for anything landing on a square: reads the captured piece
  // off the mailbox and pushes the move, expanding to all four promotions when
  // the destination is on the promotion rank.
  int promo_rank = is_white ? 7 : 0;
  auto push_capture = [&](int to_sq, Square from, Square to) {
    Piece captured = mailbox[to_sq];
    if (to.rank == promo_rank) {
      out.push_back({side, Piece::kPawn, from, to, captured, Piece::kKnight,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, captured, Piece::kBishop,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, captured, Piece::kRook,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, captured, Piece::kQueen,
                     false, false, false});
    } else {
      out.push_back({side, Piece::kPawn, from, to, captured, std::nullopt,
                     false, false, false});
    }
  };

  if (is_white) {
    Bitboard pawn_bb = pieces[Color::kWhite][Piece::kPawn];
    // --- Single pushes ---
    Bitboard single_pushes = (pawn_bb << 8) & empty;

    // Promotions (reached rank 8)
    Bitboard promotions = single_pushes & kRank8;
    while (promotions) {
      // Count trailing zeroes to find the index of the next set bit.
      int to_sq = std::countr_zero(promotions);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank - 1), to.file};
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kKnight,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kBishop,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kRook,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kQueen,
                     false, false, false});
      // Clears the lowest set bit (and everything below it); & with the
      // original keeps only the bits above it. Neat trick.
      promotions &= promotions - 1;
    }

    // Non-promotion single pushes
    // Masking off the promotion rank lets us ignore promotions here.
    Bitboard non_promo = single_pushes & ~kRank8;
    while (non_promo) {
      int to_sq = std::countr_zero(non_promo);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank - 1), to.file};
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      non_promo &= non_promo - 1;
    }

    // --- Double pushes ---
    // Pawns that single-pushed to rank 3 can push again to rank 4
    Bitboard double_pushes = ((single_pushes & kRank3) << 8) & empty;
    while (double_pushes) {
      int to_sq = std::countr_zero(double_pushes);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank - 2), to.file};
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, std::nullopt,
                     false, false, true});
      double_pushes &= double_pushes - 1;
    }

    // --- Captures ---

    Bitboard cap_east = (pawn_bb << 9) & ~kFileA & enemy;
    while (cap_east) {
      int to_sq = std::countr_zero(cap_east);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank - 1),
                     static_cast<std::uint8_t>(to.file - 1)};
      push_capture(to_sq, from, to);
      cap_east &= cap_east - 1;
    }

    Bitboard cap_west = (pawn_bb << 7) & ~kFileH & enemy;
    while (cap_west) {
      int to_sq = std::countr_zero(cap_west);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank - 1),
                     static_cast<std::uint8_t>(to.file + 1)};
      push_capture(to_sq, from, to);
      cap_west &= cap_west - 1;
    }

    // --- En Passant ---

    if (state.en_passant.has_value()) {
      Bitboard ep_bb = state.en_passant->SquareToU64();
      // Pawns one rank below the en passant square, either side of it. The
      // file masks prevent wrap around.
      Bitboard attackers =
          ((ep_bb >> 9) & ~kFileH | (ep_bb >> 7) & ~kFileA) & pawn_bb;
      while (attackers) {
        int from_sq = std::countr_zero(attackers);
        Square from = Square::FromIndex(from_sq);
        Square to = *state.en_passant;
        // I believe make move can derive where the captured pawn was, so no
        // need to record it here.
        Move en_passant_move = {side, Piece::kPawn, from,
                                to,   Piece::kPawn, std::nullopt,
                                true, false,        false};
        out.push_back(en_passant_move);
        attackers &= attackers - 1;
      }
    }

  } else {
    // --- Single pushes (black) ---
    Bitboard pawn_bb = pieces[Color::kBlack][Piece::kPawn];
    Bitboard single_pushes = (pawn_bb >> 8) & empty;

    // Promotions (reached rank 1)
    Bitboard promotions = single_pushes & kRank1;
    while (promotions) {
      int to_sq = std::countr_zero(promotions);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank + 1), to.file};
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kKnight,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kBishop,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kRook,
                     false, false, false});
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, Piece::kQueen,
                     false, false, false});
      promotions &= promotions - 1;
    }

    // Non-promotion single pushes
    Bitboard non_promo = single_pushes & ~kRank1;
    while (non_promo) {
      int to_sq = std::countr_zero(non_promo);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank + 1), to.file};
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, std::nullopt,
                     false, false, false});
      non_promo &= non_promo - 1;
    }

    // --- Double pushes (black) ---
    // Pawns that single-pushed to rank 6 can push again to rank 5
    Bitboard double_pushes = ((single_pushes & kRank6) >> 8) & empty;
    while (double_pushes) {
      int to_sq = std::countr_zero(double_pushes);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank + 2), to.file};
      out.push_back({side, Piece::kPawn, from, to, std::nullopt, std::nullopt,
                     false, false, true});
      double_pushes &= double_pushes - 1;
    }

    // --- Captures ---
    Bitboard cap_east = (pawn_bb >> 7) & ~kFileA & enemy;
    while (cap_east) {
      int to_sq = std::countr_zero(cap_east);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank + 1),
                     static_cast<std::uint8_t>(to.file - 1)};
      push_capture(to_sq, from, to);
      cap_east &= cap_east - 1;
    }
    Bitboard cap_west = (pawn_bb >> 9) & ~kFileH & enemy;
    while (cap_west) {
      int to_sq = std::countr_zero(cap_west);
      Square to = Square::FromIndex(to_sq);
      Square from = {static_cast<std::uint8_t>(to.rank + 1),
                     static_cast<std::uint8_t>(to.file + 1)};
      push_capture(to_sq, from, to);
      cap_west &= cap_west - 1;
    }
    // --- En Passant ---

    if (state.en_passant.has_value()) {
      Bitboard ep_bb = state.en_passant->SquareToU64();
      // Pawns one rank above the en passant square (black captures downwards),
      // either side of it. The file masks prevent wrap around.
      Bitboard attackers =
          ((ep_bb << 9) & ~kFileA | (ep_bb << 7) & ~kFileH) & pawn_bb;
      while (attackers) {
        int from_sq = std::countr_zero(attackers);
        Square from = Square::FromIndex(from_sq);
        Square to = *state.en_passant;
        Move en_passant_move = {side, Piece::kPawn, from,
                                to,   Piece::kPawn, std::nullopt,
                                true, false,        false};
        out.push_back(en_passant_move);
        attackers &= attackers - 1;
      }
    }
  }
}

}  // namespace move_gen
