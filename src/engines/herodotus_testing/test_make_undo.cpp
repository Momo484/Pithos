#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "../herodotus/core/herodotus_engine.hpp"
#include "../herodotus/types/move.hpp"

namespace {

struct StateSnapshot {
  Bitboard pieces[Color::kNumColors][Piece::kNumPieces];
  Mailbox mailbox;
  GameState game_state;
  uint64_t zobrist_hash = 0;
  size_t history_size = 0;
};

StateSnapshot Snapshot(const HerodotusEngine& e) {
  StateSnapshot s;
  for (int c = 0; c < Color::kNumColors; ++c) {
    for (int p = 0; p < Piece::kNumPieces; ++p) {
      s.pieces[c][p] =
          e.piece_bitboard(static_cast<Color>(c), static_cast<Piece>(p));
    }
  }
  s.mailbox = e.mailbox();
  s.game_state = e.game_state();
  s.zobrist_hash = e.zobrist_hash();
  s.history_size = e.history_size();
  return s;
}

// Returns a description of the first differing field, or "" if identical.
std::string FirstMismatch(const StateSnapshot& a, const StateSnapshot& b) {
  for (int c = 0; c < Color::kNumColors; ++c) {
    for (int p = 0; p < Piece::kNumPieces; ++p) {
      if (a.pieces[c][p] != b.pieces[c][p]) {
        return "bitboard color=" + std::to_string(c) +
               " piece=" + std::to_string(p);
      }
    }
  }
  if (a.mailbox != b.mailbox) {
    return "mailbox";
  }
  if (a.game_state.active_color != b.game_state.active_color) {
    return "activeColor";
  }
  if (a.game_state.castling_rights != b.game_state.castling_rights) {
    return "castlingRights";
  }
  if (a.game_state.half_move_clock != b.game_state.half_move_clock) {
    return "halfMoveClock";
  }
  if (a.game_state.full_move_number != b.game_state.full_move_number) {
    return "fullMoveNumber";
  }
  if (a.game_state.en_passant != b.game_state.en_passant) {
    return "enPassant";
  }
  if (a.zobrist_hash != b.zobrist_hash) {
    return "zobristHash";
  }
  if (a.history_size != b.history_size) {
    return "historySize";
  }
  return "";
}

bool MovesEqual(const std::vector<Move>& a, const std::vector<Move>& b) {
  if (a.size() != b.size()) {
    return false;
  }
  for (size_t i = 0; i < a.size(); ++i) {
    const Move& x = a[i];
    const Move& y = b[i];
    if (x.color != y.color || x.piece != y.piece || x.from != y.from ||
        x.to != y.to || x.captured != y.captured ||
        x.promotion != y.promotion || x.is_en_passant != y.is_en_passant ||
        x.is_castling != y.is_castling ||
        x.is_pawn_double_push != y.is_pawn_double_push) {
      return false;
    }
  }
  return true;
}

struct TestPosition {
  std::string name;
  std::string fen;
};

const std::vector<TestPosition> kTestPositions = {
    {"starting position", ""},
    {"kiwipete",
     "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"},
    {"position 3",
     "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"},
    {"en passant", "4k3/8/8/3pP4/8/8/8/4K3 w - d6 0 1"},
    {"promotion", "4k3/P7/8/8/8/8/8/4K3 w - - 0 1"},
    {"promotion capture", "1n2k3/P7/8/8/8/8/8/4K3 w - - 0 1"},
    {"black to move", "8/8/8/8/8/8/5k2/4K2R b K - 0 1"},
};

}  // namespace

TEST_CASE("makeMove + undoMove restore the full engine state", "[makeundo]") {
  for (const TestPosition& pos : kTestPositions) {
    INFO("position: " << pos.name);

    HerodotusEngine engine;
    if (pos.fen.empty()) {
      engine.Initialise();
    } else {
      engine.LoadFen(pos.fen);
    }

    const StateSnapshot before = Snapshot(engine);
    const std::vector<Move> original_moves = engine.GenerateAllLegalMoves();

    REQUIRE_FALSE(original_moves.empty());

    for (const Move& move : original_moves) {
      INFO("position: " << pos.name
                        << " | move from=" << static_cast<int>(move.from.rank)
                        << "," << static_cast<int>(move.from.file)
                        << " to=" << static_cast<int>(move.to.rank) << ","
                        << static_cast<int>(move.to.file) << " ep="
                        << move.is_en_passant << " castle=" << move.is_castling
                        << " promo=" << move.promotion.has_value());

      engine.MakeMove(move);
      engine.UndoMove();

      const StateSnapshot after = Snapshot(engine);
      const std::string diff = FirstMismatch(before, after);
      INFO("mismatch field: " << diff);
      REQUIRE(diff.empty());

      // Behavioral check: the same legal moves must be generated again.
      REQUIRE(MovesEqual(engine.GenerateAllLegalMoves(), original_moves));
    }
  }
}
