#pragma once
#include <string>
#include <unordered_set>

#include "board.hpp"

enum class GameResult { kOngoing, kWhiteWins, kBlackWins, kDraw };

class Game {
public:
  Game();

  /**
   * @brief Attempts to apply a UCI-formatted move to the current game state.
   * * This function parses standard UCI strings (e.g., "e2e4", "e7e8q"),
   * validates if the move is pseudo-legal and respects check conditions, and
   * applies it to the board.
   * * @param uci The Universal Chess Interface string representing the move.
   * @return true If the move was legal and successfully applied.
   * @return false If the move was illegal, improperly formatted, or the game is
   * already over.
   */
  bool SubmitBackendMove(const std::string& uci);
  void UndoBackendMove();
  bool can_undo() const { return board_.can_undo(); }

  GameResult result() const { return result_; }
  bool is_white_turn() const { return white_turn_; }
  std::string board_fen() { return board_.GenerateFen(); }
  std::unordered_set<BackendSquare, BackendSquareHash> legal_destinations(BackendSquare from);
  char square(int file, int rank) const;
  void Reset();

private:
  Board board_;
  bool white_turn_ = true;
  GameResult result_ = GameResult::kOngoing;

  /**
   * @brief Updates the current game state, by getting information from the
   * board class.
   */
  void UpdateResult();
};
