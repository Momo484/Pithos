// Material values and pawn-structure penalties adapted from
// "Simplified Evaluation Function"
// https://chessprogramming.org/Simplified_Evaluation_Function
// (CC BY-SA 3.0, chessprogramming.org contributors)

#include "core/HerodotusEngine.hpp"

class HerodotusEngine;

namespace BoardEvaluation {
// Evaluates the current board position (negamax-style, side-to-move perspective).
double evaluateCurrentPosition(const HerodotusEngine& engine);
int countDoubledPawns(const HerodotusEngine& engine, Color color);
int countIsolatedPawns(const HerodotusEngine& engine, Color color);
int countBlockedPawns(const HerodotusEngine& engine, Color color);
int pieceSquareEval(const HerodotusEngine& engine, Color color);
// helpers for pieceSquareEval, for the midgame.
int pieceSquareMGScore(Bitboard pieceBoard, Piece piece, Color color);
}  // namespace BoardEvaluation
