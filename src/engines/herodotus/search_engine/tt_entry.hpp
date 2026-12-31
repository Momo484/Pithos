#pragma once

#include <cstdint>

#include "../types/move.hpp"

namespace search_engine {
enum class TTFlag : uint8_t {
  kExact = 0,
  kLowerBound = 1,  // fail-high / beta cutoff: true score >= score
  kUpperBound = 2,  // fail-low: true score <= score
};

struct TTEntry {
  uint64_t key = 0;  // full zobrist key (collision check)
  Move best;         // best move found for this position
  int score = 0;     // negamax score from side-to-move perspective
  int depth = 0;     // the depth at which this entry was found at
  // The following flag is important as the true score of a move could
  // be obscured by the pruning of alpha-beta. Some branches are 
  // disgarded on the assumption that the opponent won't let it occur
  // so this flag descibes whether the true score is higher, lower 
  // or equal to the true score.
  TTFlag flag = TTFlag::kExact;
};
}  // namespace search_engine
