#pragma once

#include <cstddef>
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>

#include "../types/bitboard.hpp"
#include "../types/board_memento.hpp"
#include "../types/game_state.hpp"
#include "../types/move.hpp"
#include "../types/types.hpp"
#include "../search_engine/tt_entry.hpp"

// Bitboard-based chess engine. Pieces live in 12 bitboards, one per colour and
// piece type (bit 0 = a1, rank 0 is rank 1), alongside a mailbox for O(1) piece
// lookup. The engine owns the game state, move history and Zobrist hash, and
// exposes position setup, printing, move make/undo and legal move generation.

class HerodotusEngine;

namespace move_gen {
void GeneratePseudoLegalMoves(HerodotusEngine& engine, std::vector<Move>& out);
bool is_king_checked(HerodotusEngine& engine, Color side);
std::vector<Move> PseudoToLegalMoves(
    HerodotusEngine& engine, const std::vector<Move> pseudo_legal_moves);

bool ValidateMove(HerodotusEngine& engine, Move move);

}  // namespace move_gen

namespace board_evaluation {
int EvaluateCurrentPosition(const HerodotusEngine& engine);
int CountDoubledPawns(const HerodotusEngine& engine, Color color);
int CountIsolatedPawns(const HerodotusEngine& engine, Color color);
int CountBlockedPawns(const HerodotusEngine& engine, Color color);
int PieceSquareEval(const HerodotusEngine& engine, Color color,
                    bool is_endgame);
}  // namespace board_evaluation

namespace search_engine {
std::optional<Move> Search(HerodotusEngine& engine);
int Negamax(HerodotusEngine& engine, int depth);
int AlphaBeta(HerodotusEngine& engine, int depth, int alpha, int beta);
}  // namespace search_engine

class HerodotusEngine {
private:
  // ===== Data Members =====

  // pieces[colour][piece]: every set bit is one piece of that type and colour.
  PositionBitboards pieces_;

  // Whose turn it is, castling rights, move counters and en passant target.
  GameState game_state_;

  // Mementos pushed by MakeMove and popped by UndoMove, one per ply.
  std::stack<BoardMemento> history_;

  // mailbox[sq] = piece on that square, or kNumPieces when it is empty. Kept
  // in sync with the bitboards by SyncMailbox().
  Mailbox mailbox_;

  // Transposition table, using the zobrist hash to store position, if we
  // encounter a position identical to one searched before, we can early
  // return the best move found at that state, this can improve depth which
  // is fun. The current implementation only adds the best move after a full
  // depth search
  std::unordered_map<uint64_t, search_engine::TTEntry> transposition_table_;

  // === MOVE GEN FRIENDS ===
  // Move generation needs direct access to the bitboards, mailbox and game
  // state, so the free functions in move_gen are friends.
  friend void move_gen::GeneratePseudoLegalMoves(HerodotusEngine& engine,
                                                 std::vector<Move>&);
  friend bool move_gen::is_king_checked(HerodotusEngine& engine, Color side);
  friend std::vector<Move> move_gen::PseudoToLegalMoves(
      HerodotusEngine& engine, const std::vector<Move> pseudo_legal_moves);

  friend bool move_gen::ValidateMove(HerodotusEngine& engine, Move move);

  // === BOARD EVALUATION FRIENDS ===
  // Evaluates the current board position, in the negamax format.
  // There might be the need to specify current turn, but currently it takes it
  // from board state.
  friend int board_evaluation::EvaluateCurrentPosition(
      const HerodotusEngine& engine);
  friend int board_evaluation::CountDoubledPawns(const HerodotusEngine& engine,
                                                 Color color);
  friend int board_evaluation::CountIsolatedPawns(const HerodotusEngine& engine,
                                                  Color color);
  friend int board_evaluation::CountBlockedPawns(const HerodotusEngine& engine,
                                                 Color color);
  friend int board_evaluation::PieceSquareEval(const HerodotusEngine& engine,
                                               Color color, bool is_endgame);

  // === SEARCH ENGINE FRIENDS ===
  friend std::optional<Move> search_engine::Search(HerodotusEngine& engine);
  friend int search_engine::Negamax(HerodotusEngine& engine, int depth);
  friend int search_engine::AlphaBeta(HerodotusEngine& engine, int depth,
                                      int alpha, int beta);

  // === END FRIENDS ===

  // Position hash, updated incrementally on every make/undo move.
  uint64_t zobrist_hash_ = 0;

  // How many times each position hash has occurred (for repetition detection).
  std::unordered_map<uint64_t, int> board_state_hash_count_;

  // ===== Private Methods =====

  // Union of the side's piece bitboards.
  Bitboard white_pieces() const;
  Bitboard black_pieces() const;
  Bitboard all_pieces() const;

  // Rebuilds the mailbox from the bitboards; empty squares become kNumPieces.
  void SyncMailbox();

  // Computes the hash for the current position from scratch: every piece, plus
  // castling rights and side to move. Call after the board and game_state_ are
  // set up.
  void InitialiseHash();

  // Writes the standard starting position into the piece bitboards. Does not
  // touch game_state_; Initialise() calls this.
  void SetupStartingPosition();

  // Clears every piece bitboard. Does not touch game_state_.
  void ClearBoard();

public:
  // Sets up the starting position and a fresh game state, then builds the
  // mailbox, hash and magic bitboard tables. Call once at startup.
  void Initialise();

  // Prints the board as ASCII: uppercase for white, lowercase for black, '.'
  // for empty squares, rank 8 at the top.
  void PrintBoardState();

  // === MOVES

  // Applies `move` to the bitboards, mailbox, game state and hash, pushing a
  // memento so UndoMove() can restore the position.
  void MakeMove(Move move);

  // Restores the position from the most recent memento, including bitboards,
  // mailbox, game state and hash.
  void UndoMove();

  // These two functions are meant to be played one after the other and serves
  // as lean variations of the two functions above without the extreme
  // bookkeeping that isn't necessary when the move is immediately unmade.
  void MakeMoveFast(Move move);
  void UndoMoveFast(Move move);

  // This is the public facing API to request a move from the engine, it returns
  // as a UCI stirng
  std::string RequestMove();

  // This is the public facing API to send a move to the engine. The engine will
  // decode the UCI into a move and play it on it's end.
  void ReceiveMove(std::string uci);

  // === END OF MOVES

  // Generates all legal moves for the side to move.
  std::vector<Move> GenerateAllLegalMoves();

  // Evaluates the current position and returns centipawns from side-to-move perspective.
  int EvaluateBoardPosition() const;

  // Rebuilds the engine from a six-field FEN string: placement, side to move,
  // castling, en passant and both move counters.
  void LoadFen(const std::string& fen);

  // ===== Public Accessors =====

  // Current game state (side to move, castling, en passant, counters).
  const GameState& game_state() const { return game_state_; }

  // Current position hash.
  uint64_t zobrist_hash() const { return zobrist_hash_; }

  // Piece on each square (kNumPieces means empty).
  const Mailbox& mailbox() const { return mailbox_; }

  // Bitboard for one piece type and colour.
  Bitboard piece_bitboard(Color color, Piece piece) const {
    return pieces_[color][piece];
  }

  // Number of moves currently on the history stack.
  std::size_t history_size() const { return history_.size(); }
};
