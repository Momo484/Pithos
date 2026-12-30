#include "engine_adapter.hpp"

#include "core/herodotus_engine.hpp"
#include "search_engine/search_engine.hpp"
#include "types/types.hpp"

std::optional<std::string> RequestHerodotusBackendMoveUci(const std::string& fen) {
  HerodotusEngine engine;
  engine.LoadFen(fen);
  auto best = search_engine::Search(engine);
  if (!best.has_value()) {
    return std::nullopt;
  }
  return best->ToUci();
}

int EvaluateHerodotusPositionCp(const std::string& fen) {
  HerodotusEngine engine;
  engine.LoadFen(fen);
  const int side_to_move_cp = engine.EvaluateBoardPosition();
  // EvaluateBoardPosition() is side-to-move perspective; convert to White's perspective.
  return (engine.game_state().active_color == Color::kWhite) ? side_to_move_cp
                                                             : -side_to_move_cp;
}
