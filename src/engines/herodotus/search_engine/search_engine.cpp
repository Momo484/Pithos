#include "search_engine.hpp"

#include "board_evaluation/board_evaluation.hpp"
#include "core/herodotus_engine.hpp"

namespace search_engine {
std::optional<Move> Search(HerodotusEngine& engine) {
  std::vector<Move> moves = engine.GenerateAllLegalMoves();
  if (moves.empty()) {
    return std::nullopt;
  }
  int max = -kInf;
  int score = max;
  // assumption, at least one legal move available.
  Move best = moves[0];
  for (Move move : moves) {
    engine.MakeMove(move);
    score = -Negamax(engine, kDefaultSearchDepth - 1);
    if (score > max) {
      max = score;
      best = move;
    }
    engine.UndoMove();
  }
  return best;
}

int Negamax(HerodotusEngine& engine, int depth) {
  std::vector<Move> moves = engine.GenerateAllLegalMoves();
  if (moves.empty()) {
    if (move_gen::is_king_checked(engine, engine.game_state_.active_color)) {
      return -kInf;
    }
    return 0;
  }
  if (depth == 0) {
    return board_evaluation::EvaluateCurrentPosition(engine);
  }
  int max = -kInf;
  int score = max;
  for (Move move : moves) {
    engine.MakeMove(move);
    score = -Negamax(engine, depth - 1);
    if (score > max) {
      max = score;
    }
    engine.UndoMove();
  }
  return max;
}
}  // namespace search_engine
