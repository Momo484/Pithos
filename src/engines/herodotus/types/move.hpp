#pragma once

#include <optional>
#include <string>

#include "square.hpp"
#include "types.hpp"


// A fully described chess move: applying it to a position (and later undoing
// it) requires no further board lookups or chess knowledge.
struct Move {
  Color color;
  Piece piece;
  Square from;
  Square to;

  // Piece type captured, if any. For en passant the captured pawn is not on `to`.
  std::optional<Piece> captured = std::nullopt;

  // Promotion target, if any (always a pawn move; never PAWN or KING).
  std::optional<Piece> promotion = std::nullopt;

  // En passant capture: `to` is the diagonal square; the captured pawn sits
  // behind it at (from.rank, to.file).
  bool is_en_passant = false;

  // Castling: `piece` is always KING and the side (kingside/queenside) is
  // recovered from `to`. The rook movement is implicit and applied separately.
  bool is_castling = false;

  // Pawn moved two squares; the engine records the en passant target this creates.
  bool is_pawn_double_push = false;

  std::string ToUci() const {
    auto sq = [](Square s) {
      return std::string{static_cast<char>('a' + s.file),
                         static_cast<char>('1' + s.rank)};
    };

    std::string uci = sq(from) + sq(to);
    if (promotion.has_value()) {
      char p = 'q';
      switch (*promotion) {
        case Piece::kRook:
          p = 'r';
          break;
        case Piece::kBishop:
          p = 'b';
          break;
        case Piece::kKnight:
          p = 'n';
          break;
        case Piece::kQueen:
        default:
          p = 'q';
          break;
      }
      uci += p;
    }
    return uci;  // "e2e4", "e7e8q", "e1g1", ...
  }
};
