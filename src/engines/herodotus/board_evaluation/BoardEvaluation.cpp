// Material values and pawn-structure penalties adapted from
// "Simplified Evaluation Function"
// https://chessprogramming.org/Simplified_Evaluation_Function
// (CC BY-SA 3.0, chessprogramming.org contributors)

#include "BoardEvaluation.hpp"

#include "board_evaluation/PieceSquareTables.hpp"
#include "core/HerodotusEngine.hpp"

namespace BoardEvaluation {
double evaluateCurrentPosition(const HerodotusEngine& engine) {
  double evaluation = 0.0;

  // To start simple we are going to count piece values.
  int kingDiff = (std::__popcount(engine.pieces[Color::WHITE][Piece::KING])) -
                 (std::__popcount(engine.pieces[Color::BLACK][Piece::KING]));
  int queenDiff = (std::__popcount(engine.pieces[Color::WHITE][Piece::QUEEN])) -
                  (std::__popcount(engine.pieces[Color::BLACK][Piece::QUEEN]));
  int rookDiff = (std::__popcount(engine.pieces[Color::WHITE][Piece::ROOK])) -
                 (std::__popcount(engine.pieces[Color::BLACK][Piece::ROOK]));
  int bishopDiff =
      (std::__popcount(engine.pieces[Color::WHITE][Piece::BISHOP])) -
      (std::__popcount(engine.pieces[Color::BLACK][Piece::BISHOP]));
  int knightDiff =
      (std::__popcount(engine.pieces[Color::WHITE][Piece::KNIGHT])) -
      (std::__popcount(engine.pieces[Color::BLACK][Piece::KNIGHT]));
  int pawnDiff = (std::__popcount(engine.pieces[Color::WHITE][Piece::PAWN])) -
                 (std::__popcount(engine.pieces[Color::BLACK][Piece::PAWN]));
  // Material values in centipawns (wiki: P=100 N=320 B=330 R=500 Q=900
  // K=20000).
  evaluation += (20000 * kingDiff) + (900 * queenDiff) + (500 * rookDiff) +
                (330 * bishopDiff) + (320 * knightDiff) + (100 * pawnDiff);
  // NOTE: # Legal moves <=> mobility, but it is hard to do right now, we do
  // slightly later

  // Pawn conditions
  int doubledPawnDiff = countDoubledPawns(engine, Color::WHITE) -
                        countDoubledPawns(engine, Color::BLACK);
  int isolatedPawnDiff = countIsolatedPawns(engine, Color::WHITE) -
                         countIsolatedPawns(engine, Color::BLACK);
  int blockedPawnDiff = countBlockedPawns(engine, Color::WHITE) -
                        countBlockedPawns(engine, Color::BLACK);

  evaluation -= 50 * (doubledPawnDiff + isolatedPawnDiff + blockedPawnDiff);

  // pieceSquareEval returns in color perspective, this keeps everything up to
  // the return as minimax (white centric).
  evaluation += pieceSquareEval(engine, Color::WHITE) -
                pieceSquareEval(engine, Color::BLACK);

  // Return in the perspective of the active colour.
  return (engine.gameState.activeColor == Color::WHITE) ? evaluation
                                                        : -evaluation;
}

int countDoubledPawns(const HerodotusEngine& engine, Color color) {
  Bitboard pawns = engine.pieces[color][Piece::PAWN];
  // For each FILE we count the number of pawns, if greater than 1, then
  // consider it doubled, this counts tripled, but we shall not count it as
  // worse just yet.
  int doubledPawns = 0;
  for (int i = 0; i < files.size(); i++) {
    int n = std::__popcount(pawns & files[i]);
    doubledPawns += std::max(n - 1, 0);
  }
  return doubledPawns;
}

int countIsolatedPawns(const HerodotusEngine& engine, Color color) {
  Bitboard pawns = engine.pieces[color][Piece::PAWN];
  int isolatedPawns = 0;
  for (int i = 0; i < files.size(); i++) {
    int pawnsOnFile = std::__popcount(files[i] & pawns);
    int west = i - 1;
    int east = i + 1;
    bool isolatedWest = false;
    if (west >= 0) {
      if (!std::__popcount(files[west] & pawns)) {
        isolatedWest = true;
      }
    }
    bool isolatedEast = false;
    if (east < 8) {
      if (!std::__popcount(files[east] & pawns)) {
        isolatedEast = true;
      }
    }
    isolatedPawns += (isolatedEast && isolatedWest) ? pawnsOnFile : 0;
  }
  return isolatedPawns;
}

int countBlockedPawns(const HerodotusEngine& engine, Color color) {
  Bitboard pawnsAdvanced = (color == Color::WHITE)
                               ? engine.pieces[color][Piece::PAWN] << 8
                               : engine.pieces[color][Piece::PAWN] >> 8;
  return std::__popcount(pawnsAdvanced & engine.getAllPieces());
}

int pieceSquareEval(const HerodotusEngine& engine, Color color) {
  int score =
      pieceSquareMGScore(engine.pieces[color][Piece::PAWN], Piece::PAWN,
                         color) +
      pieceSquareMGScore(engine.pieces[color][Piece::KNIGHT], Piece::KNIGHT,
                         color) +
      pieceSquareMGScore(engine.pieces[color][Piece::BISHOP], Piece::BISHOP,
                         color) +
      pieceSquareMGScore(engine.pieces[color][Piece::ROOK], Piece::ROOK,
                         color) +
      pieceSquareMGScore(engine.pieces[color][Piece::QUEEN], Piece::QUEEN,
                         color) +
      pieceSquareMGScore(engine.pieces[color][Piece::KING], Piece::KING, color);
  return score;
}

int pieceSquareMGScore(Bitboard pieceBoard, Piece piece, Color color) {
  int score = 0;
  while (pieceBoard != 0) {
    int sqIndex = __builtin_ctzll(pieceBoard);
    score += PieceSquareTables::mgValue(piece, color, sqIndex);
    pieceBoard &= pieceBoard - 1;
  }
  return score;
}
}  // namespace BoardEvaluation
