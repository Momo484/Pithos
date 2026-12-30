#pragma once

#include "core/herodotus_engine.hpp"

static constexpr int kDefaultSearchDepth = 4;
static constexpr int kInf = 1'000'000;


namespace search_engine {
std::optional<Move> Search(HerodotusEngine &engine);
// The depth parameter allows us the restrict the depth of a search
// it get's decremented once for recursion.
int Negamax(HerodotusEngine& engine, int depth);
int AlphaBeta(HerodotusEngine& engine, int depth, int alpha, int beta);
}  // namespace search_engine
