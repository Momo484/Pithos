#pragma once

#include <memory>
#include <mutex>
#include <optional>
#include <string>

class HerodotusEngine;

// Persistent Herodotus session used by the frontend. A single engine instance
// is kept alive across moves so its Zobrist hash history and transposition
// table are preserved. Normal play must not reload from FEN.
class HerodotusSession {
 public:
  HerodotusSession();
  ~HerodotusSession();

  HerodotusSession(const HerodotusSession&) = delete;
  HerodotusSession& operator=(const HerodotusSession&) = delete;

  void Reset();
  // Returns false if the UCI move was not legal in the engine's current state.
  bool ApplyUci(const std::string& uci);
  // Recovery path only: rebuilds the engine from a FEN, clearing TT/history.
  void SyncFromFen(const std::string& fen);
  void Undo();

  std::optional<std::string> RequestMoveUci();
  int EvaluateCpWhite();

 private:
  std::unique_ptr<HerodotusEngine> engine_;
  std::mutex mutex_;
};
