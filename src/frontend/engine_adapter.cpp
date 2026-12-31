#include "engine_adapter.hpp"

#include <cstddef>
#include <mutex>
#include <optional>
#include <string>

#include "core/herodotus_engine.hpp"
#include "search_engine/search_engine.hpp"
#include "types/types.hpp"

HerodotusSession::HerodotusSession() : engine_(std::make_unique<HerodotusEngine>()) {
  engine_->Initialise();
}

HerodotusSession::~HerodotusSession() = default;

void HerodotusSession::Reset() {
  std::lock_guard<std::mutex> lock(mutex_);
  engine_->Initialise();
}

bool HerodotusSession::ApplyUci(const std::string& uci) {
  std::lock_guard<std::mutex> lock(mutex_);
  const std::size_t before = engine_->history_size();
  engine_->ReceiveMove(uci);
  return engine_->history_size() == before + 1;
}

void HerodotusSession::SyncFromFen(const std::string& fen) {
  std::lock_guard<std::mutex> lock(mutex_);
  engine_->LoadFen(fen);
}

void HerodotusSession::Undo() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (engine_->history_size() > 0) {
    engine_->UndoMove();
  }
}

std::optional<std::string> HerodotusSession::RequestMoveUci() {
  std::lock_guard<std::mutex> lock(mutex_);
  auto best = search_engine::Search(*engine_);
  if (!best.has_value()) {
    return std::nullopt;
  }
  return best->ToUci();
}

int HerodotusSession::EvaluateCpWhite() {
  std::lock_guard<std::mutex> lock(mutex_);
  const int side_to_move_cp = engine_->EvaluateBoardPosition();
  // EvaluateBoardPosition() is side-to-move perspective; convert to White's perspective.
  return (engine_->game_state().active_color == Color::kWhite) ? side_to_move_cp
                                                               : -side_to_move_cp;
}
