#pragma once

#include <cstdint>

#include "../types/move.hpp"

namespace search_engine {
struct TTEntry {
  uint64_t key = 0;  // full zobrist key (collision check)
  Move best;         // best move found for this position
  int score = 0;     // negamax score from side-to-move perspective
};
}  // namespace search_engine
