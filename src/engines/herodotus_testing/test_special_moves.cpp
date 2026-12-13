#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "../herodotus/core/herodotus_engine.hpp"
#include "../herodotus/types/move.hpp"

namespace {

template <typename Pred>
const Move* FindMove(const std::vector<Move>& moves, Pred pred) {
  for (const Move& m : moves) {
    if (pred(m)) {
      return &m;
    }
  }
  return nullptr;
}

const Move* FindMoveFromTo(const std::vector<Move>& moves, Square from,
                           Square to) {
  return FindMove(moves,
                  [&](const Move& m) { return m.from == from && m.to == to; });
}

bool HasKingsideCastle(const std::vector<Move>& moves, Color c) {
  return FindMove(moves, [&](const Move& m) {
           return m.is_castling && m.color == c && m.to.file > m.from.file;
         }) != nullptr;
}

bool HasQueensideCastle(const std::vector<Move>& moves, Color c) {
  return FindMove(moves, [&](const Move& m) {
           return m.is_castling && m.color == c && m.to.file < m.from.file;
         }) != nullptr;
}

// Replays: 1. e4 e5 2. Nf3 Nf6 3. Be2 d6 -> white kingside castling legal.
void ReachCastlingPosition(HerodotusEngine& e) {
  e.Initialise();

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* e4 = FindMoveFromTo(moves, {1, 4}, {3, 4});  // e2-e4
  REQUIRE(e4 != nullptr);
  e.MakeMove(*e4);

  moves = e.GenerateAllLegalMoves();
  const Move* e5 = FindMoveFromTo(moves, {6, 4}, {4, 4});  // e7-e5
  REQUIRE(e5 != nullptr);
  e.MakeMove(*e5);

  moves = e.GenerateAllLegalMoves();
  const Move* nf3 = FindMoveFromTo(moves, {0, 6}, {2, 5});  // g1-f3
  REQUIRE(nf3 != nullptr);
  e.MakeMove(*nf3);

  moves = e.GenerateAllLegalMoves();
  const Move* nf6 = FindMoveFromTo(moves, {7, 6}, {5, 5});  // g8-f6
  REQUIRE(nf6 != nullptr);
  e.MakeMove(*nf6);

  moves = e.GenerateAllLegalMoves();
  const Move* be2 = FindMoveFromTo(moves, {0, 5}, {1, 4});  // f1-e2
  REQUIRE(be2 != nullptr);
  e.MakeMove(*be2);

  moves = e.GenerateAllLegalMoves();
  const Move* d6 = FindMoveFromTo(moves, {6, 3}, {5, 3});  // d7-d6
  REQUIRE(d6 != nullptr);
  e.MakeMove(*d6);
}

}  // namespace

TEST_CASE("Castling: not available from starting position", "[castling]") {
  HerodotusEngine e;
  e.Initialise();

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  REQUIRE_FALSE(HasKingsideCastle(moves, Color::kWhite));
  REQUIRE_FALSE(HasQueensideCastle(moves, Color::kWhite));
  REQUIRE_FALSE(HasKingsideCastle(moves, Color::kBlack));
  REQUIRE_FALSE(HasQueensideCastle(moves, Color::kBlack));
}

TEST_CASE("Castling: becomes legal once the path is cleared", "[castling]") {
  HerodotusEngine e;
  ReachCastlingPosition(e);

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* o_o = FindMoveFromTo(moves, {0, 4}, {0, 6});  // e1-g1
  REQUIRE(o_o != nullptr);
  REQUIRE(o_o->is_castling);
  REQUIRE(o_o->piece == Piece::kKing);
  REQUIRE_FALSE(
      HasQueensideCastle(moves, Color::kWhite));  // b1/c1/d1 still blocked
}

TEST_CASE("Castling: illegal when king passes through an attacked square",
          "[castling]") {
  // Black rook g8 attacks g1 -> white cannot castle kingside (through check),
  // but queenside remains legal.
  HerodotusEngine e;
  e.LoadFen("4k1r1/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  REQUIRE_FALSE(HasKingsideCastle(moves, Color::kWhite));
  REQUIRE(HasQueensideCastle(moves, Color::kWhite));
}

TEST_CASE("Castling: illegal when the king is in check", "[castling]") {
  // Black rook e2 checks the white king on e1.
  HerodotusEngine e;
  e.LoadFen("4k3/8/4r3/8/8/8/8/R3K2R w KQkq - 0 1");

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  REQUIRE_FALSE(HasKingsideCastle(moves, Color::kWhite));
  REQUIRE_FALSE(HasQueensideCastle(moves, Color::kWhite));
}

TEST_CASE("Castling: makeMove places king and rook; undoMove restores",
          "[castling]") {
  HerodotusEngine e;
  ReachCastlingPosition(e);

  uint64_t pre_hash = e.zobrist_hash();
  size_t pre_history = e.history_size();

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* o_o = FindMoveFromTo(moves, {0, 4}, {0, 6});
  REQUIRE(o_o != nullptr);

  e.MakeMove(*o_o);

  // King on g1 (bit 6); rook from h1 (bit 7) to f1 (bit 5).
  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kKing) == (1ULL << 6));
  Bitboard white_rooks = e.piece_bitboard(Color::kWhite, Piece::kRook);
  REQUIRE((white_rooks & (1ULL << 5)) != 0);
  REQUIRE((white_rooks & (1ULL << 7)) == 0);
  REQUIRE(e.mailbox()[6] == Piece::kKing);
  REQUIRE(e.mailbox()[5] == Piece::kRook);
  REQUIRE(e.mailbox()[7] == Piece::kNumPieces);

  // White castling rights revoked.
  REQUIRE((e.game_state().castling_rights & GameState::kWhiteKingsideCastle) ==
          0);
  REQUIRE((e.game_state().castling_rights & GameState::kWhiteQueensideCastle) ==
          0);

  REQUIRE(e.game_state().active_color == Color::kBlack);
  REQUIRE(e.history_size() == pre_history + 1);
  REQUIRE(e.zobrist_hash() != pre_hash);

  e.UndoMove();

  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kKing) == (1ULL << 4));
  Bitboard rooks_after_undo = e.piece_bitboard(Color::kWhite, Piece::kRook);
  REQUIRE((rooks_after_undo & (1ULL << 7)) != 0);
  REQUIRE((rooks_after_undo & (1ULL << 5)) == 0);
  REQUIRE(e.mailbox()[4] == Piece::kKing);
  REQUIRE(e.mailbox()[7] == Piece::kRook);
  REQUIRE(e.game_state().active_color == Color::kWhite);
  REQUIRE(e.history_size() == pre_history);
  REQUIRE(e.zobrist_hash() == pre_hash);
}

TEST_CASE("En passant: generated immediately after a double push",
          "[enpassant]") {
  // White pawn e5, black pawn d5 (just double-pushed), ep target d6.
  HerodotusEngine e;
  e.LoadFen("4k3/8/8/3pP4/8/8/8/4K3 w - d6 0 1");

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* ep = FindMove(moves, [](const Move& m) {
    return m.is_en_passant && m.from == Square{4, 4} && m.to == Square{5, 3};
  });
  REQUIRE(ep != nullptr);
  REQUIRE(ep->piece == Piece::kPawn);
  REQUIRE(ep->captured == Piece::kPawn);
  REQUIRE(ep->color == Color::kWhite);
}

TEST_CASE("En passant: captured pawn removed on makeMove, restored on undo",
          "[enpassant]") {
  HerodotusEngine e;
  e.LoadFen("4k3/8/8/3pP4/8/8/8/4K3 w - d6 0 1");

  uint64_t pre_hash = e.zobrist_hash();
  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* ep = FindMove(moves, [](const Move& m) {
    return m.is_en_passant && m.to == Square{5, 3};
  });
  REQUIRE(ep != nullptr);

  e.MakeMove(*ep);

  // White pawn now on d6; the captured black pawn on d5 is gone.
  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kPawn) ==
          (1ULL << (5 * 8 + 3)));
  REQUIRE(e.piece_bitboard(Color::kBlack, Piece::kPawn) == 0);
  REQUIRE(e.mailbox()[5 * 8 + 3] == Piece::kPawn);
  REQUIRE(e.mailbox()[4 * 8 + 3] == Piece::kNumPieces);  // d5 empty
  REQUIRE(e.mailbox()[4 * 8 + 4] == Piece::kNumPieces);  // e5 empty
  REQUIRE_FALSE(e.game_state().en_passant.has_value());

  e.UndoMove();

  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kPawn) ==
          (1ULL << (4 * 8 + 4)));
  REQUIRE(e.piece_bitboard(Color::kBlack, Piece::kPawn) ==
          (1ULL << (4 * 8 + 3)));
  REQUIRE(e.mailbox()[4 * 8 + 4] == Piece::kPawn);
  REQUIRE(e.mailbox()[4 * 8 + 3] == Piece::kPawn);
  REQUIRE(e.game_state().en_passant == Square{5, 3});
  REQUIRE(e.zobrist_hash() == pre_hash);
}

TEST_CASE("En passant: target cleared after a non-ep move", "[enpassant]") {
  HerodotusEngine e;
  e.LoadFen("4k3/8/8/3pP4/8/8/8/4K3 w - d6 0 1");

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* ke2 = FindMoveFromTo(moves, {0, 4}, {1, 4});  // e1-e2
  REQUIRE(ke2 != nullptr);
  e.MakeMove(*ke2);
  REQUIRE_FALSE(e.game_state().en_passant.has_value());

  // Now black to move: no en passant moves present.
  moves = e.GenerateAllLegalMoves();
  REQUIRE_FALSE(FindMove(moves, [](const Move& m) { return m.is_en_passant; }));
}

TEST_CASE("En passant: pawn double push sets the target square",
          "[enpassant]") {
  HerodotusEngine e;
  e.Initialise();

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* e4 = FindMoveFromTo(moves, {1, 4}, {3, 4});  // e2-e4
  REQUIRE(e4 != nullptr);
  REQUIRE(e4->is_pawn_double_push);

  e.MakeMove(*e4);
  REQUIRE(e.game_state().en_passant == Square{2, 4});  // e3

  // Black replies with a single push; the ep target disappears.
  moves = e.GenerateAllLegalMoves();
  const Move* a6 = FindMoveFromTo(moves, {6, 0}, {5, 0});  // a7-a6
  REQUIRE(a6 != nullptr);
  REQUIRE_FALSE(a6->is_pawn_double_push);
  e.MakeMove(*a6);
  REQUIRE_FALSE(e.game_state().en_passant.has_value());
}

TEST_CASE("En passant: single push does not set a target", "[enpassant]") {
  HerodotusEngine e;
  e.Initialise();

  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* e3 = FindMoveFromTo(moves, {1, 4}, {2, 4});  // e2-e3
  REQUIRE(e3 != nullptr);
  REQUIRE_FALSE(e3->is_pawn_double_push);

  e.MakeMove(*e3);
  REQUIRE_FALSE(e.game_state().en_passant.has_value());
}

TEST_CASE("Promotion: four promotions generated at the last rank",
          "[promotion]") {
  HerodotusEngine e;
  e.LoadFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");

  std::vector<Move> moves = e.GenerateAllLegalMoves();

  int promotions = 0;
  bool saw_knight = false, saw_bishop = false, saw_rook = false,
       saw_queen = false;
  for (const Move& m : moves) {
    if (m.piece == Piece::kPawn && m.from == Square{6, 0} &&
        m.to == Square{7, 0}) {
      REQUIRE(m.promotion.has_value());
      ++promotions;
      switch (*m.promotion) {
        case Piece::kKnight:
          saw_knight = true;
          break;
        case Piece::kBishop:
          saw_bishop = true;
          break;
        case Piece::kRook:
          saw_rook = true;
          break;
        case Piece::kQueen:
          saw_queen = true;
          break;
        default:
          FAIL("promotion to invalid piece");
      }
    }
  }
  REQUIRE(promotions == 4);
  REQUIRE((saw_knight && saw_bishop && saw_rook && saw_queen));
}

TEST_CASE("Promotion: capture-promotion keeps the captured piece",
          "[promotion]") {
  // White pawn a7, black knight b8.
  HerodotusEngine e;
  e.LoadFen("1n2k3/P7/8/8/8/8/8/4K3 w - - 0 1");

  std::vector<Move> moves = e.GenerateAllLegalMoves();

  int capture_promotions = 0;
  int quiet_promotions = 0;
  for (const Move& m : moves) {
    if (m.piece != Piece::kPawn || m.from != Square{6, 0} ||
        !m.promotion.has_value()) {
      continue;
    }
    if (m.to == Square{7, 1}) {  // b8 capture
      REQUIRE(m.captured == Piece::kKnight);
      ++capture_promotions;
    } else if (m.to == Square{7, 0}) {  // a8 quiet push
      REQUIRE_FALSE(m.captured.has_value());
      ++quiet_promotions;
    }
  }
  REQUIRE(capture_promotions == 4);
  REQUIRE(quiet_promotions == 4);
}

TEST_CASE("Promotion: makeMove and undoMove round-trip", "[promotion]") {
  HerodotusEngine e;
  e.LoadFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");

  uint64_t pre_hash = e.zobrist_hash();
  std::vector<Move> moves = e.GenerateAllLegalMoves();
  const Move* promo = FindMove(moves, [](const Move& m) {
    return m.from == Square{6, 0} && m.to == Square{7, 0} &&
           m.promotion == Piece::kQueen;
  });
  REQUIRE(promo != nullptr);

  e.MakeMove(*promo);
  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kPawn) == 0);
  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kQueen) == (1ULL << (7 * 8)));
  REQUIRE(e.mailbox()[7 * 8] == Piece::kQueen);
  REQUIRE(e.mailbox()[6 * 8] == Piece::kNumPieces);

  e.UndoMove();
  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kPawn) == (1ULL << (6 * 8)));
  REQUIRE(e.piece_bitboard(Color::kWhite, Piece::kQueen) == 0);
  REQUIRE(e.mailbox()[6 * 8] == Piece::kPawn);
  REQUIRE(e.mailbox()[7 * 8] == Piece::kNumPieces);
  REQUIRE(e.zobrist_hash() == pre_hash);
}
