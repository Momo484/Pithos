#pragma once

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>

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

  // Parse a UCI move (e.g. "e2e4", "e7e8q", "e1g1"). Assumes well-formed
  // input. Castling is standard UCI (king destination, not rook capture).
  static Move FromUci(std::string_view uci, Color color, const Mailbox& mailbox,
                       Bitboard white_pieces, Bitboard black_pieces) {
    Move move{};
    move.color = color;
    move.from = SquareFromCoords(uci[0], uci[1]);
    move.to = SquareFromCoords(uci[2], uci[3]);
    move.piece = mailbox[move.from.SquareToIndex()];

    if (uci.size() == 5) {
      move.promotion = PromoFromChar(uci[4]);
    }

    const Bitboard to_mask = 1ULL << move.to.SquareToIndex();
    const Bitboard enemy = (color == Color::kWhite) ? black_pieces : white_pieces;

    if ((to_mask & enemy) != 0) {
      move.captured = mailbox[move.to.SquareToIndex()];
    }

    if (move.piece == Piece::kKing &&
        std::abs(static_cast<int>(move.to.file) - static_cast<int>(move.from.file)) == 2) {
      move.is_castling = true;
    }

    if (move.piece == Piece::kPawn &&
        std::abs(static_cast<int>(move.to.rank) - static_cast<int>(move.from.rank)) == 2) {
      move.is_pawn_double_push = true;
    }

    // En passant: pawn captures diagonally onto an empty square.
    if (move.piece == Piece::kPawn && move.from.file != move.to.file &&
        (to_mask & enemy) == 0) {
      move.is_en_passant = true;
      move.captured = Piece::kPawn;
    }

    return move;
  }

  static constexpr Square SquareFromCoords(char file, char rank) {
    return Square::FromIndex((rank - '1') * 8 + (file - 'a'));
  }

  static constexpr std::optional<Piece> PromoFromChar(char c) {
    switch (std::tolower(static_cast<unsigned char>(c))) {
      case 'q':
        return Piece::kQueen;
      case 'r':
        return Piece::kRook;
      case 'b':
        return Piece::kBishop;
      case 'n':
        return Piece::kKnight;
      default:
        return std::nullopt;
    }
  }
};
