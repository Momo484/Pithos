#include "move_gen/move_gen.hpp"

#include <bit>
#include <cstdint>

#include "core/herodotus_engine.hpp"
#include "move_gen/bishop_moves.hpp"
#include "move_gen/king_moves.hpp"
#include "move_gen/knight_moves.hpp"
#include "move_gen/pawn_moves.hpp"
#include "move_gen/queen_moves.hpp"
#include "move_gen/rook_moves.hpp"
#include "types/types.hpp"
#include "utils/bitboard_tables.hpp"
#include "utils/magic_bitboards.hpp"

namespace move_gen {

// Generates every pseudo-legal move for the engine's current position by
// calling each piece generator in turn with the right bitboards.
void GeneratePseudoLegalMoves(HerodotusEngine& engine, std::vector<Move>& out) {
  out.reserve(300);

  Color side = engine.game_state_.active_color;
  Bitboard friendly =
      (side == kWhite) ? engine.white_pieces() : engine.black_pieces();
  Bitboard enemy =
      (side == kWhite) ? engine.black_pieces() : engine.white_pieces();
  Bitboard all = engine.all_pieces();

  GeneratePawnMoves(engine.pieces_, engine.mailbox_, friendly, enemy, all, side,
                    engine.game_state_, out);
  GenerateKnightMoves(engine.pieces_, engine.mailbox_, friendly, enemy, side,
                      out);

  GenerateBishopMoves(engine.pieces_, engine.mailbox_, friendly, enemy, side,
                      out);

  GenerateRookMoves(engine.pieces_, engine.mailbox_, friendly, enemy, side,
                    out);

  GenerateQueenMoves(engine.pieces_, engine.mailbox_, friendly, enemy, side,
                     out);
  GenerateKingMoves(engine.pieces_, engine.mailbox_, friendly, enemy, all, side,
                    engine.game_state_, out);
}

// True if `side`'s king is attacked. Works backwards from the king: gather
// every attack that can reach its square, drop friendlies, then use the
// mailbox to confirm the piece on each threat square is the type that
// actually attacks along that line.
bool is_king_checked(HerodotusEngine& engine, Color side) {
  // This is somewhat long because I have not thought ahead and modularised
  // some of my move logic.

  Bitboard friendly =
      (side == kWhite) ? engine.white_pieces() : engine.black_pieces();
  Bitboard enemy =
      (side == kWhite) ? engine.black_pieces() : engine.white_pieces();
  Bitboard all = engine.all_pieces();
  Bitboard king_bb = engine.pieces_[side][Piece::kKing];
  int king_idx = std::countr_zero(king_bb);

  // Let's start with bishops/queens.
  // Diagonal threats: bishop attacks from the king square, minus friendlies.
  // We prune with the mailbox to ensure the threatening pieces are of the
  // right type.
  Bitboard diag_threats =
      magic_bitboards::bishop_attacks(king_idx, all) & ~friendly;
  while (diag_threats) {
    int threat_idx = std::countr_zero(diag_threats);
    if (engine.mailbox_[threat_idx] == Piece::kBishop ||
        engine.mailbox_[threat_idx] == Piece::kQueen) {
      return true;
    }
    diag_threats &= diag_threats - 1;
  }
  // Straight threats: same again along ranks and files with rook attacks.
  Bitboard straight_threats =
      magic_bitboards::rook_attacks(king_idx, all) & ~friendly;
  while (straight_threats) {
    int threat_idx = std::countr_zero(straight_threats);
    if (engine.mailbox_[threat_idx] == Piece::kRook ||
        engine.mailbox_[threat_idx] == Piece::kQueen) {
      return true;
    }
    straight_threats &= straight_threats - 1;
  }

  // Knight threats: the king's own attack table works here, since knight
  // attacks are symmetric.
  Bitboard knight_threats =
      bitboard_tables::kKnightAttacks[king_idx] & ~friendly;
  while (knight_threats) {
    int threat_idx = std::countr_zero(knight_threats);
    if (engine.mailbox_[threat_idx] == Piece::kKnight) {
      return true;
    }

    knight_threats &= knight_threats - 1;
  }

  // Pawn threats: just the squares shifted 7 and 9, in front of me or behind
  // me depending on which colour I am.
  Bitboard pawn_threats = 0ULL;
  if (side == Color::kWhite) {
    pawn_threats |= ((king_bb << 7) & ~kFileH);
    pawn_threats |= ((king_bb << 9) & ~kFileA);
  } else {
    pawn_threats |= ((king_bb >> 7) & ~kFileA);
    pawn_threats |= ((king_bb >> 9) & ~kFileH);
  }
  pawn_threats = pawn_threats & ~friendly;
  while (pawn_threats) {
    int threat_idx = std::countr_zero(pawn_threats);
    if (engine.mailbox_[threat_idx] == Piece::kPawn) {
      return true;
    }
    pawn_threats &= pawn_threats - 1;
  }

  return false;
}

// Filters the pseudo-legal list down to the moves that don't leave our own
// king in check, one validateMove call each.
std::vector<Move> PseudoToLegalMoves(
    HerodotusEngine& engine, const std::vector<Move> pseudo_legal_moves) {
  std::vector<Move> legal_moves;
  for (Move move : pseudo_legal_moves) {
    if (ValidateMove(engine, move)) {
      legal_moves.push_back(move);
    }
  }

  return legal_moves;
}

// True if `move` is legal: plays it out, checks the king, then undoes it.
// Castling additionally plays the transit square so the king can't move into
// or through check either.
bool ValidateMove(HerodotusEngine& engine, Move move) {
  if (move.captured == Piece::kKing) {
    return false;
  }
  if (move.is_castling) {
    // I think this is ok, since we would only validate a move made in the
    // right turn order, so checking the engine for which colour's turn it is
    // should result correctly.
    if (is_king_checked(engine, move.color)) {
      return false;
    }
    // determine if queenside or kingside
    int dir = 0;
    if (move.to.file > move.from.file) {
      // kingside castle (king moves to a higher file)
      dir = 1;
    } else {
      // queenside castle (king moves to a lower file)
      dir = -1;
    }
    Square king_square = Square::FromIndex(
        std::countr_zero(engine.pieces_[move.color][Piece::kKing]));
    Square transit_square = {king_square.rank,
                             static_cast<uint8_t>(king_square.file + dir)};
    // The transit square should be clear as per move generation logic.
    Move transit_move = {move.color,     Piece::kKing, king_square,
                         transit_square, std::nullopt, std::nullopt,
                         false,          false};
    engine.MakeMoveFast(transit_move);
    bool transit_checked = is_king_checked(engine, move.color);
    engine.UndoMoveFast(transit_move);
    if (transit_checked) {
      return false;
    }
  }
  engine.MakeMoveFast(move);
  bool legal = !is_king_checked(engine, move.color);
  engine.UndoMoveFast(move);
  return legal;
}
}  // namespace move_gen
