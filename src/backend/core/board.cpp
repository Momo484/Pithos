#include "board.hpp"

#include <cctype>
#include <cstddef>
#include <memory>

#include <assert.h>

#include "board_memento.hpp"
#include "move.hpp"
#include "pieces/bishop.hpp"
#include "pieces/king.hpp"
#include "pieces/knight.hpp"
#include "pieces/pawn.hpp"
#include "pieces/queen.hpp"
#include "pieces/rook.hpp"
#include "square.hpp"
#include "zobrist_hash.hpp"

// -- Helpers
// --------------------------------------------------------------------------------------
bool Board::OnBoard(BackendSquare sq) {
  return (sq.x >= 0 && sq.x <= 7 && sq.y >= 0 && sq.y <= 7);
}

Piece* Board::piece_at(BackendSquare sq) const {
  if (!OnBoard(sq)) {
    return nullptr;
  }

  char piece = squares_[sq.y][sq.x];
  if (piece == ' ') {
    return nullptr;
  }

  int idx = -1;
  switch (std::tolower(static_cast<unsigned char>(piece))) {
    case 'p':
      idx = std::isupper(static_cast<unsigned char>(piece)) ? 0 : 6;
      break;
    case 'n':
      idx = std::isupper(static_cast<unsigned char>(piece)) ? 1 : 7;
      break;
    case 'b':
      idx = std::isupper(static_cast<unsigned char>(piece)) ? 2 : 8;
      break;
    case 'r':
      idx = std::isupper(static_cast<unsigned char>(piece)) ? 3 : 9;
      break;
    case 'q':
      idx = std::isupper(static_cast<unsigned char>(piece)) ? 4 : 10;
      break;
    case 'k':
      idx = std::isupper(static_cast<unsigned char>(piece)) ? 5 : 11;
      break;
  }

  return idx >= 0 ? piece_singletons_[idx].get() : nullptr;
}

void Board::ClearEpTarget() { ep_target_ = {-1, -1}; }

void Board::set_ep_target(BackendSquare ep) { ep_target_ = ep; }

void Board::RevokeCastlingRights(BackendSquare sq) {
  if (sq == BackendSquare{4, 0}) {
    castling_.white_king_side = castling_.white_queen_side = false;
  }
  if (sq == BackendSquare{4, 7}) {
    castling_.black_king_side = castling_.black_queen_side = false;
  }
  if (sq == BackendSquare{0, 0}) {
    castling_.white_queen_side = false;
  }
  if (sq == BackendSquare{7, 0}) {
    castling_.white_king_side = false;
  }
  if (sq == BackendSquare{0, 7}) {
    castling_.black_queen_side = false;
  }
  if (sq == BackendSquare{7, 7}) {
    castling_.black_king_side = false;
  }
}

// -- Setup
// ----------------------------------------------------------------------------------------
Board::Board() {
  BackendZobristHash::Initialise();

  // Initialize singleton piece objects
  piece_singletons_[0] = std::make_unique<Pawn>(true);
  piece_singletons_[1] = std::make_unique<Knight>(true);
  piece_singletons_[2] = std::make_unique<Bishop>(true);
  piece_singletons_[3] = std::make_unique<Rook>(true);
  piece_singletons_[4] = std::make_unique<Queen>(true);
  piece_singletons_[5] = std::make_unique<King>(true);
  piece_singletons_[6] = std::make_unique<Pawn>(false);
  piece_singletons_[7] = std::make_unique<Knight>(false);
  piece_singletons_[8] = std::make_unique<Bishop>(false);
  piece_singletons_[9] = std::make_unique<Rook>(false);
  piece_singletons_[10] = std::make_unique<Queen>(false);
  piece_singletons_[11] = std::make_unique<King>(false);

  SetupStartingPosition();
}

void Board::SetupStartingPosition() {
  // Clear the board and all per-game history/counters so Reset is clean.
  for (int i = 0; i < 8; ++i) {
    for (int j = 0; j < 8; ++j) {
      squares_[i][j] = ' ';
    }
  }
  while (!history_.empty()) {
    history_.pop();
  }
  board_state_hash_count_.clear();
  half_move_clock_ = 0;
  full_move_clock_ = 1;
  zobrist_hash_ = 0;

  // --- BLACK PIECES (Top of the board) ---

  // Rank 8 (y = 7): Major and Minor Pieces
  squares_[7][0] = 'r';
  squares_[7][1] = 'n';
  squares_[7][2] = 'b';
  squares_[7][3] = 'q';
  squares_[7][4] = 'k';
  squares_[7][5] = 'b';
  squares_[7][6] = 'n';
  squares_[7][7] = 'r';

  // Rank 7 (y = 6): Black Pawns
  for (int i = 0; i < 8; ++i) {
    squares_[6][i] = 'p';
  }

  black_king_pos_ = {4, 7};

  // --- WHITE PIECES (Bottom of the board) ---

  // Rank 2 (y = 1): White Pawns
  for (int i = 0; i < 8; ++i) {
    squares_[1][i] = 'P';
  }

  // Rank 1 (y = 0): Major and Minor Pieces
  squares_[0][0] = 'R';
  squares_[0][1] = 'N';
  squares_[0][2] = 'B';
  squares_[0][3] = 'Q';
  squares_[0][4] = 'K';
  squares_[0][5] = 'B';
  squares_[0][6] = 'N';
  squares_[0][7] = 'R';

  white_king_pos_ = {4, 0};

  // Reset the En Passant target since it's the start of the game
  ClearEpTarget();
  castling_ = {};

  // we compute our initialse zobristHash here
  for (int y = 0; y < 8; ++y) {
    for (int x = 0; x < 8; ++x) {
      if (squares_[y][x] != ' ') {
        zobrist_hash_ ^= BackendZobristHash::piece_hash(squares_[y][x], {x, y});
      }
    }
  }
  zobrist_hash_ ^= BackendZobristHash::castling_hash(
      castling_.white_king_side, castling_.white_queen_side,
      castling_.black_king_side, castling_.black_queen_side);
  zobrist_hash_ ^= BackendZobristHash::to_move_hash(true);  // White to move
  ++board_state_hash_count_[zobrist_hash_];
}

// -- Check Detection
// ------------------------------------------------------------------------------
bool Board::is_king_checked(bool is_white) {
  // ray cast from the king
  // first we find the king, we could keep a reference, but that seems
  // unnecessary.

  BackendSquare king_pos = is_white ? white_king_pos_ : black_king_pos_;

  // Opponent symbols we test against
  char opp_queen = is_white ? 'q' : 'Q';
  char opp_rook = is_white ? 'r' : 'R';
  char opp_bishop = is_white ? 'b' : 'B';
  char opp_knight = is_white ? 'n' : 'N';
  char opp_pawn = is_white ? 'p' : 'P';
  char opp_king = is_white ? 'k' : 'K';  // for adjacent-king adjacency rule

  // ── Diagonals: bishops / queens ──
  for (auto [dx, dy] : {std::pair{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}) {
    BackendSquare sq = king_pos;
    while (true) {
      sq.x += dx;
      sq.y += dy;
      if (!OnBoard(sq)) {
        break;
      }
      Piece* p = piece_at(sq);
      if (!p) {
        continue;
      }
      if (p->is_white() == is_white) {
        break;  // friendly blocker
      }
      char s = p->symbol();
      if (s == opp_bishop || s == opp_queen) {
        return true;
      }
      break;  // any other enemy just blocks
    }
  }

  // ── Straights: rooks / queens ──
  for (auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
    BackendSquare sq = king_pos;
    while (true) {
      sq.x += dx;
      sq.y += dy;
      if (!OnBoard(sq)) {
        break;
      }
      Piece* p = piece_at(sq);
      if (!p) {
        continue;
      }
      if (p->is_white() == is_white) {
        break;
      }
      char s = p->symbol();
      if (s == opp_rook || s == opp_queen) {
        return true;
      }
      break;
    }
  }

  // ── Knights ──
  for (auto [dx, dy] : {std::pair{2, 1},
                        {2, -1},
                        {-2, 1},
                        {-2, -1},
                        {1, 2},
                        {1, -2},
                        {-1, 2},
                        {-1, -2}}) {
    BackendSquare sq = {king_pos.x + dx, king_pos.y + dy};
    if (!OnBoard(sq)) {
      continue;
    }
    Piece* p = piece_at(sq);
    if (p && p->is_white() != is_white && p->symbol() == opp_knight) {
      return true;
    }
  }

  // ── Pawns ──
  // White king is attacked by black pawns coming from above (dy = +1 from king)
  int pawn_dir = is_white ? 1 : -1;
  for (int dx : {-1, 1}) {
    BackendSquare sq = {king_pos.x + dx, king_pos.y + pawn_dir};
    if (!OnBoard(sq)) {
      continue;
    }
    Piece* p = piece_at(sq);
    if (p && p->is_white() != is_white && p->symbol() == opp_pawn) {
      return true;
    }
  }

  // ── Adjacent king (prevents kings walking next to each other) ──
  for (auto [dx, dy] : {std::pair{1, 0},
                        {-1, 0},
                        {0, 1},
                        {0, -1},
                        {1, 1},
                        {1, -1},
                        {-1, 1},
                        {-1, -1}}) {
    BackendSquare sq = {king_pos.x + dx, king_pos.y + dy};
    if (!OnBoard(sq)) {
      continue;
    }
    Piece* p = piece_at(sq);
    if (p && p->is_white() != is_white && p->symbol() == opp_king) {
      return true;
    }
  }

  return false;
}

bool Board::CheckThreeFoldRepitition() {
  auto it = board_state_hash_count_.find(zobrist_hash_);
  return it != board_state_hash_count_.end() && it->second >= 3;
}

// -- Legal move generation
// ------------------------------------------------------------------------
bool Board::ValidateBackendMove(BackendMove move) {
  if (move.type() == BackendMoveType::kCastleKingSide ||
      move.type() == BackendMoveType::kCastleQueenSide) {
    // essentially check if the king can move one move to the right, then check
    // if it can do the castle but first, the king may not already be in check
    bool iswhite = move.is_white();
    if (is_king_checked(iswhite)) {
      return false;
    }
    int file_dir = (move.type() == BackendMoveType::kCastleKingSide) ? 1 : -1;
    BackendSquare king_square = iswhite ? white_king_pos_ : black_king_pos_;
    BackendSquare transit_square = {king_square.x + file_dir, king_square.y};
    BackendMove transit_move(king_square, transit_square, BackendMoveType::kNormal, iswhite);
    MakeBackendMove(transit_move);
    bool transit_checked = is_king_checked(iswhite);
    UndoBackendMove();
    if (transit_checked) {
      return false;
    }
  }
  // Do the normal checking
  MakeBackendMove(move);
  bool legal = !is_king_checked(move.is_white());
  UndoBackendMove();
  return legal;
}

std::vector<BackendMove> Board::PseudoToLegalBackendMoves(const std::vector<BackendMove> moves) {
  std::vector<BackendMove> legal_moves;
  for (BackendMove move : moves) {
    if (ValidateBackendMove(move)) {
      legal_moves.push_back(move);
    }
  }
  return legal_moves;
}

std::vector<BackendMove> Board::GenerateAllLegalBackendMoves(bool is_white_turn) {
  std::vector<BackendMove> pseudo_legal_moves;
  for (int i = 0; i < 8; ++i) {
    for (int j = 0; j < 8; ++j) {
      Piece* piece = piece_at({j, i});
      if (piece != nullptr && piece->is_white() == is_white_turn) {
        std::vector<BackendMove> piece_pseudo_legal =
            piece->legal_moves(*this, {j, i});
        pseudo_legal_moves.insert(pseudo_legal_moves.end(),
                                  piece_pseudo_legal.begin(),
                                  piece_pseudo_legal.end());
      }
    }
  }
  std::vector<BackendMove> legal_moves = PseudoToLegalBackendMoves(pseudo_legal_moves);
  return legal_moves;
}

// -- makeBackendMove
// -------------------------------------------------------------------------------------
void Board::MakeBackendMove(BackendMove move) {
  // push the snapshot
  history_.push({move, ep_target_, castling_, half_move_clock_});

  BackendSquare from = move.from();
  BackendSquare to = move.to();
  char moving_piece = squares_[from.y][from.x];
  char captured_piece = squares_[to.y][to.x];

  // removing the current state from the zobrist hash
  zobrist_hash_ ^= BackendZobristHash::piece_hash(moving_piece, from);
  zobrist_hash_ ^= BackendZobristHash::castling_hash(
      castling_.white_king_side, castling_.white_queen_side,
      castling_.black_king_side, castling_.black_queen_side);
  if (ep_target_.x != -1) {
    zobrist_hash_ ^= BackendZobristHash::en_passant_hash(ep_target_);
  }
  // Toggle the white-to-move component (to_move_hash(false) is zero).
  zobrist_hash_ ^= BackendZobristHash::to_move_hash(true);

  ep_target_ = {-1, -1};

  if (!move.is_white()) {
    // we increment fullBackendMoveClock on black turns.
    ++full_move_clock_;
  }

  if (std::tolower(static_cast<unsigned char>(moving_piece)) == 'k') {
    if (move.is_white()) {
      white_king_pos_ = to;
    } else {
      black_king_pos_ = to;
    }
  }

  switch (move.type()) {
    case BackendMoveType::kNormal: {
      if (std::tolower(static_cast<unsigned char>(moving_piece)) == 'p') {
        // reset halfBackendMoveClock on pawn move.
        half_move_clock_ = 0;
      }
      squares_[to.y][to.x] = moving_piece;
      squares_[from.y][from.x] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(moving_piece, to);
      break;
    }
    case BackendMoveType::kCapture: {
      // removing the captured piece from the hash.
      char captured_piece = squares_[to.y][to.x];
      zobrist_hash_ ^= BackendZobristHash::piece_hash(captured_piece, to);
      squares_[to.y][to.x] = moving_piece;
      squares_[from.y][from.x] = ' ';
      // reset halfBackendMoveClock on capture.
      half_move_clock_ = 0;
      zobrist_hash_ ^= BackendZobristHash::piece_hash(moving_piece, to);
      break;
    }
    case BackendMoveType::kDoublePawnPush: {
      squares_[to.y][to.x] = moving_piece;
      squares_[from.y][from.x] = ' ';
      ep_target_ = {from.x, (from.y + to.y) / 2};
      zobrist_hash_ ^= BackendZobristHash::piece_hash(moving_piece, to);
      zobrist_hash_ ^= BackendZobristHash::en_passant_hash(ep_target_);
      break;
    }
    case BackendMoveType::kEnPassant: {
      char captured_pawn =
          std::isupper(static_cast<unsigned char>(moving_piece)) ? 'p' : 'P';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(captured_pawn, {to.x, from.y});
      squares_[to.y][to.x] = moving_piece;
      squares_[from.y][from.x] = ' ';
      // Remove the captured pawn — it sits on 'to.x' but at the
      // moving pawn's original rank, not the destination rank
      squares_[from.y][to.x] = ' ';
      half_move_clock_ = 0;
      zobrist_hash_ ^= BackendZobristHash::piece_hash(moving_piece, to);
      break;
    }

    case BackendMoveType::kCastleKingSide: {
      int r = from.y;
      // King: e→g
      squares_[r][6] = moving_piece;
      squares_[r][4] = ' ';
      // Rook: h→f
      char rook = squares_[r][7];
      squares_[r][5] = rook;
      squares_[r][7] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {7, r});
      zobrist_hash_ ^= BackendZobristHash::piece_hash(moving_piece, {6, r});
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {5, r});
      break;
    }

    case BackendMoveType::kCastleQueenSide: {
      int r = from.y;
      // King: e→c
      squares_[r][2] = moving_piece;
      squares_[r][4] = ' ';
      // Rook: a→d
      char rook = squares_[r][0];
      squares_[r][3] = rook;
      squares_[r][0] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {0, r});
      zobrist_hash_ ^= BackendZobristHash::piece_hash(moving_piece, {2, r});
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {3, r});
      break;
    }

    case BackendMoveType::kPromotion: {
      char captured_piece = squares_[to.y][to.x];
      if (captured_piece != ' ') {
        zobrist_hash_ ^= BackendZobristHash::piece_hash(captured_piece, to);
      }
      char promotion_piece = move.promotion_piece();
      squares_[to.y][to.x] = promotion_piece;
      squares_[from.y][from.x] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(promotion_piece, to);
      half_move_clock_ = 0;
      break;
    }
  }

  RevokeCastlingRights(from);
  RevokeCastlingRights(to);

  zobrist_hash_ ^= BackendZobristHash::castling_hash(
      castling_.white_king_side, castling_.white_queen_side,
      castling_.black_king_side, castling_.black_queen_side);

  ++board_state_hash_count_[zobrist_hash_];
}

// -- undoBackendMove
// -------------------------------------------------------------------------------------
void Board::UndoBackendMove() {
  assert(!history_.empty() && "undoBackendMove called with empty history");
  BoardMemento memento = std::move(history_.top());
  history_.pop();

  --board_state_hash_count_[zobrist_hash_];

  const BackendMove& move = memento.move;
  BackendSquare from = move.from();
  BackendSquare to = move.to();

  // Remove the current position's hash components before restoring state.
  char piece = squares_[to.y][to.x];
  zobrist_hash_ ^= BackendZobristHash::piece_hash(piece, to);
  zobrist_hash_ ^= BackendZobristHash::castling_hash(
      castling_.white_king_side, castling_.white_queen_side,
      castling_.black_king_side, castling_.black_queen_side);
  if (ep_target_.x != -1) {
    zobrist_hash_ ^= BackendZobristHash::en_passant_hash(ep_target_);
  }
  zobrist_hash_ ^= BackendZobristHash::to_move_hash(true);

  // restoring previous state.
  ep_target_ = memento.prev_ep_target;
  castling_ = memento.prev_castling;
  half_move_clock_ = memento.half_move_clock;

  if (!move.is_white()) {
    // we decrement our fullBackendMoveClock since we undid a black move
    --full_move_clock_;
  }

  // update the king position
  if (std::tolower(static_cast<unsigned char>(piece)) == 'k') {
    if (move.is_white()) {
      white_king_pos_ = from;
    } else {
      black_king_pos_ = from;
    }
  }

  switch (move.type()) {
    case BackendMoveType::kNormal:
      squares_[from.y][from.x] = piece;
      squares_[to.y][to.x] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(piece, from);
      break;

    case BackendMoveType::kCapture: {
      char captured_piece = move.captured_piece_symbol();
      squares_[from.y][from.x] = piece;
      squares_[to.y][to.x] = captured_piece;
      zobrist_hash_ ^= BackendZobristHash::piece_hash(piece, from);
      zobrist_hash_ ^= BackendZobristHash::piece_hash(captured_piece, to);
      break;
    }

    case BackendMoveType::kDoublePawnPush:
      squares_[from.y][from.x] = piece;
      squares_[to.y][to.x] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(piece, from);
      break;

    case BackendMoveType::kEnPassant: {
      char captured_pawn = !move.is_white() ? 'P' : 'p';
      squares_[from.y][from.x] = piece;
      squares_[to.y][to.x] = ' ';
      squares_[from.y][to.x] = captured_pawn;
      zobrist_hash_ ^= BackendZobristHash::piece_hash(piece, from);
      zobrist_hash_ ^= BackendZobristHash::piece_hash(captured_pawn, {to.x, from.y});
      break;
    }

    case BackendMoveType::kCastleKingSide: {
      int r = from.y;
      squares_[r][4] = piece;
      squares_[r][6] = ' ';
      char rook = squares_[r][5];
      squares_[r][7] = rook;
      squares_[r][5] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(piece, from);
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {5, r});
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {7, r});
      break;
    }

    case BackendMoveType::kCastleQueenSide: {
      int r = from.y;
      squares_[r][4] = piece;
      squares_[r][2] = ' ';
      char rook = squares_[r][3];
      squares_[r][0] = rook;
      squares_[r][3] = ' ';
      zobrist_hash_ ^= BackendZobristHash::piece_hash(piece, from);
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {3, r});
      zobrist_hash_ ^= BackendZobristHash::piece_hash(rook, {0, r});
      break;
    }

    case BackendMoveType::kPromotion: {
      char pawn_piece = move.is_white() ? 'P' : 'p';
      char captured_piece = move.captured_piece_symbol();
      squares_[from.y][from.x] = pawn_piece;
      if (captured_piece != 0) {
        squares_[to.y][to.x] = captured_piece;
        zobrist_hash_ ^= BackendZobristHash::piece_hash(captured_piece, to);
      } else {
        squares_[to.y][to.x] = ' ';
      }
      zobrist_hash_ ^= BackendZobristHash::piece_hash(pawn_piece, from);
      break;
    }
  }

  // Restore castling rights and en passant target in zobrist.
  zobrist_hash_ ^= BackendZobristHash::castling_hash(
      castling_.white_king_side, castling_.white_queen_side,
      castling_.black_king_side, castling_.black_queen_side);
  if (ep_target_.x != -1) {
    zobrist_hash_ ^= BackendZobristHash::en_passant_hash(ep_target_);
  }
}

// -- FEN generation
// -------------------------------------------------------------------------------
std::string Board::GenerateFen() {
  std::string fen = "";

  // First Field: piece position
  for (int rank = 7; rank >= 0; --rank) {
    int empty = 0;
    for (int file = 0; file < 8; ++file) {
      char current = squares_[rank][file];
      if (current == ' ') {
        ++empty;
      } else {
        if (empty != 0) {
          fen += std::to_string(empty);
          empty = 0;
        }
        fen += current;
      }
    }
    if (empty != 0) {
      fen += std::to_string(empty);
    }
    if (rank != 0) {
      fen += '/';
    }
  }
  fen += " ";

  // Second Field: Active Colours
  bool white_turn = true;
  if (!history_.empty()) {
    const BoardMemento& memento = history_.top();
    white_turn = !memento.move.is_white();
  }
  fen += white_turn ? "w" : "b";
  fen += " ";

  // Third Field: Castling Rights
  std::string castle_str = "";
  if (castling_.white_king_side) {
    castle_str += 'K';
  }
  if (castling_.white_queen_side) {
    castle_str += 'Q';
  }
  if (castling_.black_king_side) {
    castle_str += 'k';
  }
  if (castling_.black_queen_side) {
    castle_str += 'q';
  }
  fen += castle_str.empty() ? "-" : castle_str;
  fen += " ";

  // Fourth Field: En Passant
  if (ep_target_.x == -1 || ep_target_.y == -1) {
    fen += "-";
  } else {
    fen += static_cast<char>('a' + ep_target_.x);
    fen += static_cast<char>('1' + ep_target_.y);
  }
  fen += " ";

  // Fifth Field: Half BackendMove Clock
  fen += std::to_string(half_move_clock_);
  fen += " ";

  // Sixth Field: Full move clock
  fen += std::to_string(full_move_clock_);

  return fen;
}
