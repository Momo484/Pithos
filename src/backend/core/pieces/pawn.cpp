#include "pawn.hpp"

#include <cstddef>

Pawn::Pawn(bool white) : Piece(white, (white ? 'P' : 'p')) {}

Pawn::~Pawn() {
  // Destructor
}

std::vector<BackendMove> Pawn::legal_moves(const Board& board, BackendSquare position) {
  std::vector<BackendMove> moves;

  // 1. Setup our multipliers and ranks based on color
  int dir = is_white_ ? 1 : -1;
  int ep_rank =
      is_white_ ? 4 : 3;  // The Y-index where En Passant is legally possible
  int leap_rank = is_white_ ? 1 : 6;
  int promotion_rank = is_white_ ? 7 : 0;

  // --- FORWARD PUSH ---
  BackendSquare forward = {position.x, position.y + dir};
  bool can_move_forward = false;

  // Bounds check to ensure we don't march off the board
  if (board.OnBoard(forward) && board.piece_at(forward) == nullptr) {
    if (forward.y == promotion_rank) {
      moves.push_back(BackendMove(position, forward, BackendMoveType::kPromotion, is_white_,
                           0, is_white_ ? 'Q' : 'q'));
      moves.push_back(BackendMove(position, forward, BackendMoveType::kPromotion, is_white_,
                           0, is_white_ ? 'N' : 'n'));
      moves.push_back(BackendMove(position, forward, BackendMoveType::kPromotion, is_white_,
                           0, is_white_ ? 'R' : 'r'));
      moves.push_back(BackendMove(position, forward, BackendMoveType::kPromotion, is_white_,
                           0, is_white_ ? 'B' : 'b'));
    } else {
      moves.push_back(BackendMove(position, forward, BackendMoveType::kNormal, is_white_));
    }
    can_move_forward = true;
  }

  // --- DOUBLE PUSH (LEAP) ---
  BackendSquare leap = {position.x, position.y + (2 * dir)};
  if (can_move_forward && position.y == leap_rank && board.OnBoard(leap) &&
      board.piece_at(leap) == nullptr) {
    moves.push_back(BackendMove(position, leap, BackendMoveType::kDoublePawnPush, is_white_));
  }

  // --- DIAGONAL CAPTURES ---
  // Left Diagonal
  BackendSquare left_diag = {position.x - 1, position.y + dir};
  if (board.OnBoard(left_diag)) {
    Piece* target = board.piece_at(left_diag);
    // Ensure there is a piece AND it belongs to the enemy
    if (target != nullptr && target->is_white() != this->is_white_) {
      if (left_diag.y == promotion_rank) {
        moves.push_back(BackendMove(position, left_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'Q' : 'q'));
        moves.push_back(BackendMove(position, left_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'N' : 'n'));
        moves.push_back(BackendMove(position, left_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'R' : 'r'));
        moves.push_back(BackendMove(position, left_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'B' : 'b'));
      } else {
        moves.push_back(BackendMove(position, left_diag, BackendMoveType::kCapture, is_white_,
                             target->symbol(), ' '));
      }
    }
  }

  // Right Diagonal
  BackendSquare right_diag = {position.x + 1, position.y + dir};
  if (board.OnBoard(right_diag)) {
    Piece* target = board.piece_at(right_diag);
    if (target != nullptr && target->is_white() != this->is_white_) {
      if (right_diag.y == promotion_rank) {
        moves.push_back(BackendMove(position, right_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'Q' : 'q'));
        moves.push_back(BackendMove(position, right_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'N' : 'n'));
        moves.push_back(BackendMove(position, right_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'R' : 'r'));
        moves.push_back(BackendMove(position, right_diag, BackendMoveType::kPromotion,
                             is_white_, target->symbol(),
                             is_white_ ? 'B' : 'b'));
      } else {
        moves.push_back(BackendMove(position, right_diag, BackendMoveType::kCapture, is_white_,
                             target->symbol(), ' '));
      }
    }
  }

  // --- EN PASSANT ---
  BackendSquare current_ep_target = board.ep_target();

  // Only allow EP if we are actually on the correct rank AND a target exists
  if (position.y == ep_rank && current_ep_target.x != -1) {
    if (left_diag == current_ep_target) {
      // Note: En Passant ALWAYS captures a Pawn, so you can safely pass 'P' or
      // 'p' here if your BackendMove constructor requires the captured piece symbol.
      moves.push_back(BackendMove(position, left_diag, BackendMoveType::kEnPassant, is_white_,
                           is_white_ ? 'p' : 'P', ' '));
    }

    if (right_diag == current_ep_target) {
      moves.push_back(BackendMove(position, right_diag, BackendMoveType::kEnPassant,
                           is_white_, is_white_ ? 'p' : 'P', ' '));
    }
  }

  return moves;
}
