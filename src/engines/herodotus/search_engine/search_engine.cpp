#include "search_engine.hpp"

#include "board_evaluation/board_evaluation.hpp"
#include "core/herodotus_engine.hpp"
#include "search_engine/tt_entry.hpp"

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
  uint64_t hash = engine.zobrist_hash();
  // if we have done a root search from this position before
  // we can early return.
  if (auto it = engine.transposition_table_.find(hash);
      it != engine.transposition_table_.end() && it->second.key == hash) {
    return it->second.best;
  }
  for (Move move : moves) {
    engine.MakeMove(move);
    // Negamax is no longer used, function kept for reference.
    // alpha-beta parameters are the worst case assumptions. The player's
    // worst case best move is terrible and the oppositions is very good.
    score = -AlphaBeta(engine, kDefaultSearchDepth - 1, -kInf, kInf);
    engine.UndoMove();
    if (score > max) {
      max = score;
      best = move;
    }
  }
  // for the current board state record the best move.
  engine.transposition_table_[hash] = search_engine::TTEntry{hash, best, max};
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
  // This allows to better depth in known
  // positions.
  uint64_t hash = engine.zobrist_hash();
  if (auto it = engine.transposition_table_.find(hash);
      it != engine.transposition_table_.end() && it->second.key == hash) {
    return it->second.score;
  }
  if (depth == 0) {
    return board_evaluation::EvaluateCurrentPosition(engine);
  }
  int max = -kInf;
  int score = max;
  for (Move move : moves) {
    engine.MakeMove(move);
    score = -Negamax(engine, depth - 1);
    engine.UndoMove();
    if (score > max) {
      max = score;
    }
  }
  return max;
}

int AlphaBeta(HerodotusEngine& engine, int depth, int alpha, int beta) {
  std::vector<Move> moves = engine.GenerateAllLegalMoves();
  if (moves.empty()) {
    if (move_gen::is_king_checked(engine, engine.game_state_.active_color)) {
      return -kInf;
    }
    return 0;
  }
  // This allows to better depth in known
  // positions.
  uint64_t hash = engine.zobrist_hash();
  if (auto it = engine.transposition_table_.find(hash);
      it != engine.transposition_table_.end() && it->second.key == hash) {
    return it->second.score;
  }

  if (depth == 0) {
    return board_evaluation::EvaluateCurrentPosition(engine);
  }
  int max = -kInf;
  int score = max;
  for (Move move : moves) {
    engine.MakeMove(move);
    // The best score we can get is the negative of the best score
    // achievable from the next position, since negamax is person
    // dependent.
    // we pass in negatives of alpha and beta since perspectives
    // switch.
    score = -AlphaBeta(engine, depth - 1, -beta, -alpha);
    engine.UndoMove();
    if (score > max) {
      max = score;
    }
    // alpha relates to the best score that we can achieve.
    if (max > alpha) {
      alpha = max;
    }
    // beta is the best score the opposition can achieve
    // since this branch can only lead to a worse outcome
    // then we can assume that the player above does not play this
    // branch and we break.
    if (alpha >= beta) {
      break;
    }
  }
  return max;
}
}  // namespace search_engine
