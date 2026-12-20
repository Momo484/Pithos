#pragma once
#include <cstdint>
#include <memory>
#include <stack>
#include <string>
#include <unordered_map>

#include "board_memento.hpp"
#include "pieces/piece.hpp"
#include "square.hpp"

class Piece;

class Board {
private:
  char squares_[8][8];
  // we keep static piece objects for logic calls
  std::unique_ptr<Piece> piece_singletons_[12];

  BackendSquare ep_target_ = {-1, -1};
  CastlingRights castling_{};
  std::stack<BoardMemento> history_;
  BackendSquare black_king_pos_;
  BackendSquare white_king_pos_;

  int half_move_clock_ = 0;
  int full_move_clock_ = 1;

  // new boardStateHashCount, keeps track of previously seen board states with
  // a zobristHash.
  uint64_t zobrist_hash_ = 0;
  std::unordered_map<uint64_t, int> board_state_hash_count_;

  /**
   * @brief Takes a list of pseudoLegal moves and filters it, by determining
   * which moves are legal This is achieved by naively making the move, checking
   * if the current sides king is in check Then undoing the move, given the
   * king's status, the move is either legal (unchecked) or filtered out
   * @return A list of legal moves that are playable.
   */
  std::vector<BackendMove> PseudoToLegalBackendMoves(const std::vector<BackendMove> moves);

  /**
   * @brief Naivly tries to revoke the castling rights of the piece at the
   * square in question
   */
  void RevokeCastlingRights(BackendSquare sq);

public:
  Board();
  ~Board() = default;

  /**
   * @brief Clears the board, and places all pieces in their starting position.
   */
  void SetupStartingPosition();

  /**
   * @brief finds and returns a raw pointer to the piece at the given square.
   * @return A raw pointer to a piece at the square passed in by the parameter.
   */
  Piece* piece_at(BackendSquare sq) const;

  /**
   * @brief returns the character of the piece at the particular square on the
   * board
   * @return a character of the piece at square.
   */
  char square(BackendSquare sq) const { return squares_[sq.y][sq.x]; };

  /**
   * @brief Helper function that determines if a given square is on the chess
   * board
   * @return true if the square is on the board
   * @return false if the square is not on the board.
   */
  static bool OnBoard(BackendSquare sq);

  BackendSquare ep_target() const { return ep_target_; };
  CastlingRights castling_rights() const { return castling_; }

  /**
   * @brief Checks if any given pseudolegal move is valid, by making the move,
   * checking the condition of the player in turn's king and undoing the move
   * @return true if the move is valid.
   * @return false if the move isn not valid.
   */
  bool ValidateBackendMove(BackendMove move);
  /**
   * @brief Given a move, makes the move on the board, taking into account the
   * type of move it was also saves the previous state of the board in a
   * snapshot, so the move history may be replayed
   */
  void MakeBackendMove(BackendMove move);
  /**
   * @brief takes the most recent move in the history stack and undo's it,
   * returning the board and game to it's previous state.
   */
  void UndoBackendMove();
  bool can_undo() const { return !history_.empty(); }

  /**
   * @brief Through a series of spot and raycast checking determines if the
   * given player's king is in check
   * @return True if the king is in check
   * @return False if the king is not in check
   */
  bool is_king_checked(bool is_white);
  /**
   * @brief For a given player, generates all the legal moves that that player
   * may make, without putting their king in check.
   * @return A list of moves that are legal to make at the current point in the
   * game.
   */
  std::vector<BackendMove> GenerateAllLegalBackendMoves(bool is_white_turn);
  /**
   * @brief Scans the board state board for any repeated board states, if the
   * count is every >= 3, return true
   * @return True if a board state has been repeated three times
   * @return False if a board state has not been repeated three times.
   */
  bool CheckThreeFoldRepitition();

  void ClearEpTarget();
  void set_ep_target(BackendSquare sq);

  /**
   * @return The FEN notation string of the given board state, (FULL).
   */
  std::string GenerateFen();

  /**
   * @brief Get the current zobrist hash of the board state
   *
   */
  uint64_t zobrist_hash() const { return zobrist_hash_; }
};
