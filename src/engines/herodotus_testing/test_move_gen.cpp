#include <bit>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "../herodotus/core/herodotus_engine.hpp"
#include "../herodotus/move_gen/move_gen.hpp"
#include "../herodotus/types/move.hpp"

namespace {

void Setup(HerodotusEngine& e, const std::string& fen) {
  if (fen.empty()) {
    e.Initialise();
  } else {
    e.LoadFen(fen);
  }
}

}  // namespace

TEST_CASE("MoveGen: starting position has 20 legal moves with expected splits",
          "[movegen]") {
  HerodotusEngine engine;
  Setup(engine, "");

  std::vector<Move> moves = engine.GenerateAllLegalMoves();
  REQUIRE(moves.size() == 20);

  int pawn_moves = 0, knight_moves = 0, bishop_moves = 0, rook_moves = 0,
      queen_moves = 0, king_moves = 0;
  for (const Move& m : moves) {
    switch (m.piece) {
      case Piece::kPawn:
        ++pawn_moves;
        break;
      case Piece::kKnight:
        ++knight_moves;
        break;
      case Piece::kBishop:
        ++bishop_moves;
        break;
      case Piece::kRook:
        ++rook_moves;
        break;
      case Piece::kQueen:
        ++queen_moves;
        break;
      case Piece::kKing:
        ++king_moves;
        break;
      default:
        break;
    }
    REQUIRE_FALSE(m.is_castling);
    REQUIRE_FALSE(m.is_en_passant);
  }

  REQUIRE(pawn_moves == 16);
  REQUIRE(knight_moves == 4);
  REQUIRE(bishop_moves == 0);
  REQUIRE(rook_moves == 0);
  REQUIRE(queen_moves == 0);
  REQUIRE(king_moves == 0);
}

TEST_CASE("MoveGen: every legal move leaves the mover's king out of check",
          "[movegen]") {
  const std::vector<std::string> positions = {
      "",
      "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
      "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
      "4k3/8/8/3pP4/8/8/8/4K3 w - d6 0 1",
      "4k3/P7/8/8/8/8/8/4K3 w - - 0 1",
      "8/8/8/8/8/8/5k2/4K2R b K - 0 1",
  };

  for (const std::string& fen : positions) {
    INFO("position: " << (fen.empty() ? std::string("start") : fen));

    HerodotusEngine engine;
    Setup(engine, fen);

    std::vector<Move> moves = engine.GenerateAllLegalMoves();
    REQUIRE_FALSE(moves.empty());

    for (const Move& m : moves) {
      engine.MakeMove(m);

      // Both sides must have exactly one king afterwards.
      REQUIRE(std::popcount(
                  engine.piece_bitboard(Color::kWhite, Piece::kKing)) == 1);
      REQUIRE(std::popcount(
                  engine.piece_bitboard(Color::kBlack, Piece::kKing)) == 1);

      // The mover must not have left their own king in check.
      REQUIRE_FALSE(move_gen::is_king_checked(engine, m.color));

      engine.UndoMove();
    }
  }
}
