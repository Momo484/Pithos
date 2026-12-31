#pragma once

// Material values and pawn-structure penalties adapted from
// "Simplified Evaluation Function"
// https://chessprogramming.org/Simplified_Evaluation_Function
// (CC BY-SA 3.0, chessprogramming.org contributors)

#include "core/herodotus_engine.hpp"

namespace board_evaluation {
// Evaluates the current board position (negamax-style, side-to-move perspective).
int EvaluateCurrentPosition(const HerodotusEngine& engine);
int CountDoubledPawns(const HerodotusEngine& engine, Color color);
int CountIsolatedPawns(const HerodotusEngine& engine, Color color);
int CountBlockedPawns(const HerodotusEngine& engine, Color color);
int PieceSquareEval(const HerodotusEngine& engine, Color color, bool is_endgame);
// helpers for pieceSquareEval, for the midgame.
int PieceSquareScore(Bitboard piece_board, Piece piece, Color color, bool is_endgame);
bool IsEndgame(int non_pawn_material_white, int non_pawn_material_black);
}  // namespace board_evaluation
