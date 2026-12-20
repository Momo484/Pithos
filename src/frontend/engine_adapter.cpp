#include "engine_adapter.hpp"

#include "core/herodotus_engine.hpp"
#include "search_engine/search_engine.hpp"

std::optional<std::string> RequestHerodotusBackendMoveUci(const std::string& fen) {
  HerodotusEngine engine;
  engine.LoadFen(fen);
  auto best = search_engine::Search(engine);
  if (!best.has_value()) {
    return std::nullopt;
  }
  return best->ToUci();
}
