#include <bit>
// Material values and pawn-structure penalties adapted from
// "Simplified Evaluation Function"
// https://chessprogramming.org/Simplified_Evaluation_Function
// (CC BY-SA 3.0, chessprogramming.org contributors)

#include "board_evaluation.hpp"
#include "board_evaluation/piece_square_tables.hpp"
#include "core/herodotus_engine.hpp"

namespace board_evaluation {
int EvaluateCurrentPosition(const HerodotusEngine& engine) {
  int evaluation = 0.0;

  // To start simple we are going to count piece values.
  //
  int num_white_king =
      std::popcount(engine.pieces_[Color::kWhite][Piece::kKing]);
  int num_black_king =
      std::popcount(engine.pieces_[Color::kBlack][Piece::kKing]);

  int num_white_queen =
      std::popcount(engine.pieces_[Color::kWhite][Piece::kQueen]);
  int num_black_queen =
      std::popcount(engine.pieces_[Color::kBlack][Piece::kQueen]);

  int num_white_rook =
      std::popcount(engine.pieces_[Color::kWhite][Piece::kRook]);
  int num_black_rook =
      std::popcount(engine.pieces_[Color::kBlack][Piece::kRook]);

  int num_white_bishop =
      std::popcount(engine.pieces_[Color::kWhite][Piece::kBishop]);
  int num_black_bishop =
      std::popcount(engine.pieces_[Color::kBlack][Piece::kBishop]);

  int num_white_knight =
      std::popcount(engine.pieces_[Color::kWhite][Piece::kKnight]);
  int num_black_knight =
      std::popcount(engine.pieces_[Color::kBlack][Piece::kKnight]);

  int num_white_pawn =
      std::popcount(engine.pieces_[Color::kWhite][Piece::kPawn]);
  int num_black_pawn =
      std::popcount(engine.pieces_[Color::kBlack][Piece::kPawn]);

  int king_diff = num_white_king - num_black_king;
  int queen_diff = num_white_queen - num_black_queen;
  int rook_diff = num_white_rook - num_black_rook;
  int bishop_diff = num_white_bishop - num_black_bishop;
  int knight_diff = num_white_knight - num_black_knight;
  int pawn_diff = num_white_pawn - num_black_pawn;

  // Material values in centipawns (wiki: P=100 N=320 B=330 R=500 Q=900
  // K=20000).
  evaluation += (20000 * king_diff) + (900 * queen_diff) + (500 * rook_diff) +
                (330 * bishop_diff) + (320 * knight_diff) + (100 * pawn_diff);
  // NOTE: # Legal moves <=> mobility, but it is hard to do right now, we do
  // slightly later

  // Pawn conditions
  int doubled_pawn_diff = CountDoubledPawns(engine, Color::kWhite) -
                          CountDoubledPawns(engine, Color::kBlack);
  int isolated_pawn_diff = CountIsolatedPawns(engine, Color::kWhite) -
                           CountIsolatedPawns(engine, Color::kBlack);
  int blocked_pawn_diff = CountBlockedPawns(engine, Color::kWhite) -
                          CountBlockedPawns(engine, Color::kBlack);

  evaluation -=
      50 * (doubled_pawn_diff + isolated_pawn_diff + blocked_pawn_diff);

  int non_pawn_material_white = (3 * (num_white_knight + num_white_bishop)) +
                                (5 * (num_white_rook)) + (9 * (num_white_queen));
  int non_pawn_material_black = (3 * (num_black_knight + num_black_bishop)) +
                                (5 * (num_black_rook)) + (9 * (num_black_queen));
  bool is_endgame = IsEndgame(non_pawn_material_white, non_pawn_material_black);

  // pieceSquareEval returns in color perspective, this keeps everything up to
  // the return as minimax (white centric).
  evaluation += PieceSquareEval(engine, Color::kWhite, is_endgame) -
                PieceSquareEval(engine, Color::kBlack, is_endgame);

  // Return in the perspective of the active colour.
  return (engine.game_state_.active_color == Color::kWhite) ? evaluation
                                                            : -evaluation;
}

int CountDoubledPawns(const HerodotusEngine& engine, Color color) {
  Bitboard pawns = engine.pieces_[color][Piece::kPawn];
  // For each FILE we count the number of pawns, if greater than 1, then
  // consider it doubled, this counts tripled, but we shall not count it as
  // worse just yet.
  int doubled_pawns = 0;
  for (int i = 0; i < kFiles.size(); ++i) {
    int n = std::popcount(pawns & kFiles[i]);
    doubled_pawns += std::max(n - 1, 0);
  }
  return doubled_pawns;
}

int CountIsolatedPawns(const HerodotusEngine& engine, Color color) {
  Bitboard pawns = engine.pieces_[color][Piece::kPawn];
  int isolated_pawns = 0;
  for (int i = 0; i < kFiles.size(); ++i) {
    int pawns_on_file = std::popcount(kFiles[i] & pawns);
    int west = i - 1;
    int east = i + 1;
    bool isolated_west = false;
    if (west >= 0) {
      if (!std::popcount(kFiles[west] & pawns)) {
        isolated_west = true;
      }
    }
    bool isolated_east = false;
    if (east < 8) {
      if (!std::popcount(kFiles[east] & pawns)) {
        isolated_east = true;
      }
    }
    isolated_pawns += (isolated_east && isolated_west) ? pawns_on_file : 0;
  }
  return isolated_pawns;
}

int CountBlockedPawns(const HerodotusEngine& engine, Color color) {
  Bitboard pawns_advanced = (color == Color::kWhite)
                                ? engine.pieces_[color][Piece::kPawn] << 8
                                : engine.pieces_[color][Piece::kPawn] >> 8;
  return std::popcount(pawns_advanced & engine.all_pieces());
}

int PieceSquareEval(const HerodotusEngine& engine, Color color,
                    bool is_endgame) {
  int score = PieceSquareScore(engine.pieces_[color][Piece::kPawn],
                               Piece::kPawn, color, is_endgame) +
              PieceSquareScore(engine.pieces_[color][Piece::kKnight],
                               Piece::kKnight, color, is_endgame) +
              PieceSquareScore(engine.pieces_[color][Piece::kBishop],
                               Piece::kBishop, color, is_endgame) +
              PieceSquareScore(engine.pieces_[color][Piece::kRook],
                               Piece::kRook, color, is_endgame) +
              PieceSquareScore(engine.pieces_[color][Piece::kQueen],
                               Piece::kQueen, color, is_endgame) +
              PieceSquareScore(engine.pieces_[color][Piece::kKing],
                               Piece::kKing, color, is_endgame);
  return score;
}

int PieceSquareScore(Bitboard piece_board, Piece piece, Color color,
                     bool is_endgame) {
  int score = 0;
  while (piece_board != 0) {
    int sq_index = std::countr_zero(piece_board);
    score += piece_square_tables::PSValue(piece, color, sq_index, is_endgame);
    piece_board &= piece_board - 1;
  }
  return score;
}

// We start with a simple endgame determining heuristic, we can expand
// this to a blending type later.
bool IsEndgame(int non_pawn_material_white, int non_pawn_material_black) {
  return (non_pawn_material_white < 14) && (non_pawn_material_black < 14);
}
}  // namespace board_evaluation
