// Material values and pawn-structure penalties adapted from
// "Simplified Evaluation Function"
// https://chessprogramming.org/Simplified_Evaluation_Function
// (CC BY-SA 3.0, chessprogramming.org contributors)

#include "core/herodotus_engine.hpp"

class HerodotusEngine;

namespace board_evaluation {
// Evaluates the current board position (negamax-style, side-to-move perspective).
double EvaluateCurrentPosition(const HerodotusEngine& engine);
int CountDoubledPawns(const HerodotusEngine& engine, Color color);
int CountIsolatedPawns(const HerodotusEngine& engine, Color color);
int CountBlockedPawns(const HerodotusEngine& engine, Color color);
int PieceSquareEval(const HerodotusEngine& engine, Color color);
// helpers for pieceSquareEval, for the midgame.
int PieceSquareMgScore(Bitboard piece_board, Piece piece, Color color);
}  // namespace board_evaluation
