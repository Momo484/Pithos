#include "herodotus_engine.hpp"

#include <bit>
#include <cassert>
#include <cctype>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "hash/zobrist_hash.hpp"
#include "types/game_state.hpp"
#include "utils/magic_bitboards.hpp"

// Implementation of the engine: position setup, FEN loading, board printing,
// and move make/undo with incremental mailbox and hash updates.

// Writes the standard starting position into the piece bitboards.
void HerodotusEngine::SetupStartingPosition() {
  // White starts on ranks 1-2 (board indices 0-1), black on ranks 7-8 (6-7).

  // White pawns: all 8 pawns on rank 2 (bits 8-15)
  pieces_[Color::kWhite][Piece::kPawn] = 0x000000000000FF00ULL;

  // White knights: b1 (bit 1) and g1 (bit 6)
  pieces_[Color::kWhite][Piece::kKnight] = 0x0000000000000042ULL;

  // White bishops: c1 (bit 2) and f1 (bit 5)
  pieces_[Color::kWhite][Piece::kBishop] = 0x0000000000000024ULL;

  // White rooks: a1 (bit 0) and h1 (bit 7)
  pieces_[Color::kWhite][Piece::kRook] = 0x0000000000000081ULL;

  // White queen: d1 (bit 3)
  pieces_[Color::kWhite][Piece::kQueen] = 0x0000000000000008ULL;

  // White king: e1 (bit 4)
  pieces_[Color::kWhite][Piece::kKing] = 0x0000000000000010ULL;

  // Black pawns: all 8 pawns on rank 7 (bits 48-55)
  pieces_[Color::kBlack][Piece::kPawn] = 0x00FF000000000000ULL;

  // Black knights: b8 (bit 57) and g8 (bit 62)
  pieces_[Color::kBlack][Piece::kKnight] = 0x4200000000000000ULL;

  // Black bishops: c8 (bit 58) and f8 (bit 61)
  pieces_[Color::kBlack][Piece::kBishop] = 0x2400000000000000ULL;

  // Black rooks: a8 (bit 56) and h8 (bit 63)
  pieces_[Color::kBlack][Piece::kRook] = 0x8100000000000000ULL;

  // Black queen: d8 (bit 59)
  pieces_[Color::kBlack][Piece::kQueen] = 0x0800000000000000ULL;

  // Black king: e8 (bit 60)
  pieces_[Color::kBlack][Piece::kKing] = 0x1000000000000000ULL;
}

// Clears every piece bitboard.
void HerodotusEngine::ClearBoard() {
  for (auto& color_array : pieces_) {
    for (auto& bb : color_array) {
      bb = 0ULL;
    }
  }
}

Bitboard HerodotusEngine::white_pieces() const {
  // Union all white piece bitboards to get occupancy.
  return pieces_[Color::kWhite][Piece::kPawn] |
         pieces_[Color::kWhite][Piece::kBishop] |
         pieces_[Color::kWhite][Piece::kKing] |
         pieces_[Color::kWhite][Piece::kKnight] |
         pieces_[Color::kWhite][Piece::kRook] |
         pieces_[Color::kWhite][Piece::kQueen];
}

Bitboard HerodotusEngine::black_pieces() const {
  // Union all black piece bitboards to get occupancy.
  return pieces_[Color::kBlack][Piece::kPawn] |
         pieces_[Color::kBlack][Piece::kBishop] |
         pieces_[Color::kBlack][Piece::kKing] |
         pieces_[Color::kBlack][Piece::kKnight] |
         pieces_[Color::kBlack][Piece::kRook] |
         pieces_[Color::kBlack][Piece::kQueen];
}

Bitboard HerodotusEngine::all_pieces() const {
  // Union both colours to get total occupancy.
  return white_pieces() | black_pieces();
}

// Sets up the starting position and a fresh game state, then builds the
// mailbox, hash and magic bitboard tables.
void HerodotusEngine::Initialise() {
  // Clear the board to ensure a clean state.
  ClearBoard();

  // Set up the starting position.
  SetupStartingPosition();

  // Reset the game state.
  game_state_.active_color = Color::kWhite;
  game_state_.castling_rights = 0x0F;  // All castling rights available
  game_state_.half_move_clock = 0;
  game_state_.full_move_number = 1;
  game_state_.en_passant = std::nullopt;

  // Build the mailbox from the bitboards.
  SyncMailbox();

  // Compute the Zobrist hash.
  InitialiseHash();

  // Build the magic bitboard attack tables.
  magic_bitboards::InitMagicBitboards();
}

// Rebuilds the engine from a six-field FEN string. The parser is lenient: a
// missing side to move or move counters fall back to white to move and move 1.
void HerodotusEngine::LoadFen(const std::string& fen) {
  ClearBoard();

  game_state_ = GameState{};
  game_state_.active_color = Color::kWhite;
  game_state_.castling_rights = 0;
  game_state_.half_move_clock = 0;
  game_state_.full_move_number = 1;
  game_state_.en_passant = std::nullopt;

  std::istringstream stream(fen);
  std::string board_field, color_field, castling_field, ep_field, half_field,
      full_field;
  stream >> board_field >> color_field >> castling_field >> ep_field >>
      half_field >> full_field;

  // 1. Piece placement: rank 8 first, '/' separated.
  int rank = 7;
  int file = 0;
  for (char ch : board_field) {
    if (ch == '/') {
      --rank;
      file = 0;
    } else if (std::isdigit(static_cast<unsigned char>(ch))) {
      file += ch - '0';
    } else {
      bool is_white = std::isupper(static_cast<unsigned char>(ch));
      Piece piece;
      switch (std::tolower(static_cast<unsigned char>(ch))) {
        case 'p':
          piece = Piece::kPawn;
          break;
        case 'n':
          piece = Piece::kKnight;
          break;
        case 'b':
          piece = Piece::kBishop;
          break;
        case 'r':
          piece = Piece::kRook;
          break;
        case 'q':
          piece = Piece::kQueen;
          break;
        case 'k':
          piece = Piece::kKing;
          break;
        default:
          piece = Piece::kNumPieces;
          break;
      }
      pieces_[is_white ? Color::kWhite : Color::kBlack][piece] |=
          (1ULL << (rank * 8 + file));
      ++file;
    }
  }

  // 2. Active colour.
  if (color_field == "b") {
    game_state_.active_color = Color::kBlack;
  }

  // 3. Castling rights.
  game_state_.castling_rights = 0;
  for (char ch : castling_field) {
    switch (ch) {
      case 'K':
        game_state_.castling_rights |= GameState::kWhiteKingsideCastle;
        break;
      case 'Q':
        game_state_.castling_rights |= GameState::kWhiteQueensideCastle;
        break;
      case 'k':
        game_state_.castling_rights |= GameState::kBlackKingsideCastle;
        break;
      case 'q':
        game_state_.castling_rights |= GameState::kBlackQueensideCastle;
        break;
      default:
        break;
    }
  }

  // 4. En passant target square.
  game_state_.en_passant = std::nullopt;
  if (ep_field != "-" && ep_field.size() == 2) {
    int ep_file = ep_field[0] - 'a';
    int ep_rank = ep_field[1] - '1';
    if (ep_file >= 0 && ep_file < 8 && ep_rank >= 0 && ep_rank < 8) {
      game_state_.en_passant = Square{static_cast<std::uint8_t>(ep_rank),
                                      static_cast<std::uint8_t>(ep_file)};
    }
  }

  // 5. Move counters.
  game_state_.half_move_clock = half_field.empty() ? 0 : std::stoi(half_field);
  game_state_.full_move_number = full_field.empty() ? 1 : std::stoi(full_field);

  SyncMailbox();
  InitialiseHash();
  magic_bitboards::InitMagicBitboards();
}

// Computes the position hash from scratch: XOR every piece, then the castling
// rights and side to move. Also clears the repetition count map.
void HerodotusEngine::InitialiseHash() {
  zobrist_hash_ = 0;
  ZobristHash::Initialise();

  for (int color = 0; color < Color::kNumColors; ++color) {
    for (int piece_type = 0; piece_type < Piece::kNumPieces; ++piece_type) {
      Bitboard bb = pieces_[color][piece_type];
      while (bb) {
        int sq = std::countr_zero(bb);
        zobrist_hash_ ^= ZobristHash::piece_hash(static_cast<Piece>(piece_type),
                                                 static_cast<Color>(color),
                                                 Square::FromIndex(sq));
        bb &= bb - 1;
      }
    }
  }

  zobrist_hash_ ^= ZobristHash::castling_hash(
      game_state_.castling_rights & game_state_.kWhiteKingsideCastle,
      game_state_.castling_rights & game_state_.kWhiteQueensideCastle,
      game_state_.castling_rights & game_state_.kBlackKingsideCastle,
      game_state_.castling_rights & game_state_.kBlackQueensideCastle);
  zobrist_hash_ ^= ZobristHash::to_move_hash(game_state_.active_color);

  board_state_hash_count_.clear();
  transposition_table_.clear();
}

// Rebuilds the mailbox from the bitboards, setting empty squares to kNumPieces.
void HerodotusEngine::SyncMailbox() {
  for (auto& entry : mailbox_) {
    entry = Piece::kNumPieces;
  }
  for (int color = 0; color < Color::kNumColors; ++color) {
    for (int piece_type = 0; piece_type < Piece::kNumPieces; ++piece_type) {
      Bitboard bb = pieces_[color][piece_type];
      while (bb) {
        int sq = std::countr_zero(bb);
        mailbox_[sq] = static_cast<Piece>(piece_type);
        bb &= bb - 1;
      }
    }
  }
}

// Prints the board as ASCII: uppercase for white, lowercase for black, '.' for
// empty squares, rank 8 at the top.
void HerodotusEngine::PrintBoardState() {
  // Grid for printing: board[0] is rank 8.
  std::vector<std::vector<char>> board(8, std::vector<char>(8, '.'));

  // Iterate through each colour and piece type.
  for (int side = 0; side < Color::kNumColors; ++side) {
    bool is_white = (side == Color::kWhite) ? true : false;

    for (int piece = 0; piece < Piece::kNumPieces; ++piece) {
      // Character for this piece (the king is the default).
      char piece_char = 'k';  // Default to king, overridden below
      if (piece == Piece::kPawn) {
        piece_char = 'p';
      } else if (piece == Piece::kBishop) {
        piece_char = 'b';
      } else if (piece == Piece::kKnight) {
        piece_char = 'n';
      } else if (piece == Piece::kRook) {
        piece_char = 'r';
      } else if (piece == Piece::kQueen) {
        piece_char = 'q';
      }

      // Convert to uppercase for white pieces.
      if (is_white) {
        piece_char = std::toupper(piece_char);
      }

      // Place each piece of this type on the board.
      Bitboard bb = pieces_[side][piece];
      while (bb != 0) {
        // Find the position of the next set bit.
        int offset = std::countr_zero(bb);

        bb ^= (1ULL << offset);

        // Convert bit offset to (rank, file) coordinates.
        int curr_rank = offset / 8;
        int curr_file = offset % 8;

        // board[7 - currRank] flips vertically so rank 8 appears at the top.
        board[7 - curr_rank][curr_file] = piece_char;
      }
    }
  }

  for (int i = 0; i < 8; ++i) {
    for (int j = 0; j < 8; ++j) {
      std::cout << board[i][j] << " ";
    }
    std::cout << std::endl;
  }
}

// Applies `move` to the bitboards, mailbox, game state and hash, then pushes a
// memento so undoMove() can restore the position.
void HerodotusEngine::MakeMove(Move move) {
  history_.push({move, game_state_});
  Square from = move.from;
  Square to = move.to;
  auto sq_idx = [](Square s) { return s.rank * 8 + s.file; };
  Piece moving_piece = mailbox_[sq_idx(from)];

  // Remove the current state from the hash.
  zobrist_hash_ ^= ZobristHash::piece_hash(moving_piece, move.color, from);
  zobrist_hash_ ^= ZobristHash::castling_hash(
      game_state_.castling_rights & game_state_.kWhiteKingsideCastle,
      game_state_.castling_rights & game_state_.kWhiteQueensideCastle,
      game_state_.castling_rights & game_state_.kBlackKingsideCastle,
      game_state_.castling_rights & game_state_.kBlackQueensideCastle);

  if (game_state_.en_passant.has_value()) {
    zobrist_hash_ ^= ZobristHash::en_passant_hash(*game_state_.en_passant);
  }
  // Every move toggles the side to move.
  zobrist_hash_ ^= ZobristHash::to_move_hash(Color::kWhite);

  // Clear the en passant target; a double push may set a new one below.
  game_state_.en_passant = std::nullopt;

  // The halfmove clock resets after any pawn move or capture.
  if (move.piece == Piece::kPawn || move.captured.has_value()) {
    game_state_.half_move_clock = 0;
  }

  if (move.color == Color::kBlack) {
    // The full move number advances after black's move.
    ++game_state_.full_move_number;
  }

  if (move.is_castling) {
    // Castling: the king moves two squares and the rook hops over it.
    int dir = move.to.file > move.from.file ? 1 : -1;
    pieces_[move.color][Piece::kKing] = 0;
    pieces_[move.color][Piece::kKing] = move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kKing;
    // Derive the rook's from and to squares on this side's back rank.
    Bitboard rank = move.color == Color::kWhite ? kRank1 : kRank8;
    std::uint8_t rank_num = move.color == Color::kWhite ? 0 : 7;
    if (dir == 1) {
      // Kingside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileH);
      pieces_[move.color][Piece::kRook] |= (rank & kFileF);
      mailbox_[rank_num * 8 + 7] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 5] = Piece::kRook;
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 7});
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 5});

    } else {
      // Queenside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileA);
      pieces_[move.color][Piece::kRook] |= (rank & kFileD);
      mailbox_[rank_num * 8 + 0] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 3] = Piece::kRook;
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 0});
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 3});
    }
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, to);
  } else if (move.is_en_passant) {
    // En passant: move our pawn, then remove the captured pawn, which sits on
    // the same rank as `from` and the same file as `to`.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kPawn;
    Square captured_pawn = {move.from.rank, move.to.file};
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][Piece::kPawn] &= ~captured_pawn.SquareToU64();
    mailbox_[sq_idx(captured_pawn)] = Piece::kNumPieces;

    // Update the hash for both pawns.
    zobrist_hash_ ^=
        ZobristHash::piece_hash(Piece::kPawn, other, captured_pawn);
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, to);
  } else if (move.is_pawn_double_push) {
    // Double push: move the pawn and record the en passant target behind it.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kPawn;
    // The pawn's old square was already XORed out of the hash above.
    int dir = move.color == Color::kWhite ? 1 : -1;
    Square new_en_passant = {static_cast<std::uint8_t>(move.from.rank + dir),
                             move.from.file};
    game_state_.en_passant = new_en_passant;
    zobrist_hash_ ^= ZobristHash::en_passant_hash(new_en_passant);
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, to);
  } else if (move.promotion.has_value()) {
    // Promotion (checked before captures, since a promotion can also capture).
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][*move.promotion] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = *move.promotion;
    zobrist_hash_ ^= ZobristHash::piece_hash(*move.promotion, move.color, to);
    if (move.captured.has_value()) {
      Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
      pieces_[other][*move.captured] &= ~move.to.SquareToU64();
      zobrist_hash_ ^= ZobristHash::piece_hash(*move.captured, other, move.to);
    }
  } else if (move.captured.has_value()) {
    // Capture: move our piece first, then clear the captured piece.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = move.piece;
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, to);

    // Remove the captured piece and its hash.
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][*move.captured] &= ~move.to.SquareToU64();
    zobrist_hash_ ^= ZobristHash::piece_hash(*move.captured, other, move.to);
  } else {
    // Quiet move: only our piece moves.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = move.piece;
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, to);
  }

  // Castling rights are lost when the king or a corner rook moves, or when a
  // corner rook is captured.
  auto revoke_castling_right = [&](Square sq, Piece p, Color c) {
    if (p == Piece::kKing) {
      if (c == Color::kWhite) {
        game_state_.castling_rights &= ~(game_state_.kWhiteKingsideCastle |
                                         game_state_.kWhiteQueensideCastle);
      } else {
        game_state_.castling_rights &= ~(game_state_.kBlackKingsideCastle |
                                         game_state_.kBlackQueensideCastle);
      }
    } else if (p == Piece::kRook) {
      switch (sq_idx(sq)) {
        case 0:  // a1
          game_state_.castling_rights &= ~game_state_.kWhiteQueensideCastle;
          break;
        case 7:  // h1
          game_state_.castling_rights &= ~game_state_.kWhiteKingsideCastle;
          break;
        case 56:  // a8
          game_state_.castling_rights &= ~game_state_.kBlackQueensideCastle;
          break;
        case 63:  // h8
          game_state_.castling_rights &= ~game_state_.kBlackKingsideCastle;
          break;
        default:
          break;
      }
    }
  };
  revoke_castling_right(move.from, move.piece, move.color);
  if (move.captured.has_value()) {
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    revoke_castling_right(move.to, *move.captured, other);
  }

  zobrist_hash_ ^= ZobristHash::castling_hash(
      game_state_.castling_rights & game_state_.kWhiteKingsideCastle,
      game_state_.castling_rights & game_state_.kWhiteQueensideCastle,
      game_state_.castling_rights & game_state_.kBlackKingsideCastle,
      game_state_.castling_rights & game_state_.kBlackQueensideCastle);

  game_state_.active_color =
      move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
  ++board_state_hash_count_[zobrist_hash_];
}

// Restores the position from the most recent memento, undoing the hash, game
// state, bitboard and mailbox changes made by makeMove().
void HerodotusEngine::UndoMove() {
  assert(!history_.empty() && "undoMove called with empty history");
  BoardMemento memento = std::move(history_.top());
  history_.pop();
  auto sq_idx = [](Square s) { return s.rank * 8 + s.file; };
  --board_state_hash_count_[zobrist_hash_];

  const Move& move = memento.move;

  // Remove the current state from the hash.
  if (!move.promotion.has_value()) {
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, move.to);
  }
  zobrist_hash_ ^= ZobristHash::castling_hash(
      game_state_.castling_rights & game_state_.kWhiteKingsideCastle,
      game_state_.castling_rights & game_state_.kWhiteQueensideCastle,
      game_state_.castling_rights & game_state_.kBlackKingsideCastle,
      game_state_.castling_rights & game_state_.kBlackQueensideCastle);

  if (game_state_.en_passant.has_value()) {
    zobrist_hash_ ^= ZobristHash::en_passant_hash(*game_state_.en_passant);
  }
  zobrist_hash_ ^= ZobristHash::to_move_hash(Color::kWhite);

  game_state_ = memento.state;

  // Re-add the en passant hash for the restored (pre-move) position.
  if (game_state_.en_passant.has_value()) {
    zobrist_hash_ ^= ZobristHash::en_passant_hash(*game_state_.en_passant);
  }

  if (move.is_castling) {
    // Castling: move the king back, then the rook.
    pieces_[move.color][Piece::kKing] = 0;
    pieces_[move.color][Piece::kKing] = move.from.SquareToU64();

    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    mailbox_[sq_idx(move.from)] = Piece::kKing;

    Bitboard rank = move.color == Color::kWhite ? kRank1 : kRank8;
    std::uint8_t rank_num = move.color == Color::kWhite ? 0 : 7;
    int dir = move.to.file > move.from.file ? 1 : -1;

    if (dir == 1) {
      // Kingside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileF);
      pieces_[move.color][Piece::kRook] |= (rank & kFileH);
      mailbox_[rank_num * 8 + 5] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 7] = Piece::kRook;
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 5});
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 7});
    } else {
      // Queenside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileD);
      pieces_[move.color][Piece::kRook] |= (rank & kFileA);
      mailbox_[rank_num * 8 + 3] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 0] = Piece::kRook;
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 3});
      zobrist_hash_ ^=
          ZobristHash::piece_hash(Piece::kRook, move.color, {rank_num, 0});
    }
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, move.from);
  } else if (move.is_en_passant) {
    // En passant: put our pawn back and restore the captured pawn.
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    mailbox_[sq_idx(move.from)] = Piece::kPawn;

    Square captured_pawn = {move.from.rank, move.to.file};
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][Piece::kPawn] |= captured_pawn.SquareToU64();
    mailbox_[sq_idx(captured_pawn)] = Piece::kPawn;

    zobrist_hash_ ^=
        ZobristHash::piece_hash(Piece::kPawn, other, captured_pawn);
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, move.from);

  } else if (move.is_pawn_double_push) {
    // Double push: put the pawn back; the en passant target came from the
    // memento.
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    mailbox_[sq_idx(move.from)] = Piece::kPawn;
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, move.from);
  } else if (move.promotion.has_value()) {
    // Promotion: restore the pawn and remove the promoted piece.
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    pieces_[move.color][*move.promotion] &= ~move.to.SquareToU64();
    mailbox_[sq_idx(move.from)] = Piece::kPawn;
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    zobrist_hash_ ^=
        ZobristHash::piece_hash(*move.promotion, move.color, move.to);
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, move.from);
    if (move.captured.has_value()) {
      Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
      pieces_[other][*move.captured] |= move.to.SquareToU64();
      mailbox_[sq_idx(move.to)] = *move.captured;
      zobrist_hash_ ^= ZobristHash::piece_hash(*move.captured, other, move.to);
    }
  } else if (move.captured.has_value()) {
    // Capture: put our piece back, then restore the captured piece.
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    mailbox_[sq_idx(move.from)] = move.piece;
    mailbox_[sq_idx(move.to)] = *move.captured;
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, move.from);

    // Restore the captured piece and its hash.
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][*move.captured] |= move.to.SquareToU64();
    zobrist_hash_ ^= ZobristHash::piece_hash(*move.captured, other, move.to);
  } else {
    // Quiet move: put our piece back.
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    mailbox_[sq_idx(move.from)] = move.piece;
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    zobrist_hash_ ^= ZobristHash::piece_hash(move.piece, move.color, move.from);
  }

  zobrist_hash_ ^= ZobristHash::castling_hash(
      game_state_.castling_rights & game_state_.kWhiteKingsideCastle,
      game_state_.castling_rights & game_state_.kWhiteQueensideCastle,
      game_state_.castling_rights & game_state_.kBlackKingsideCastle,
      game_state_.castling_rights & game_state_.kBlackQueensideCastle);
}

void HerodotusEngine::MakeMoveFast(Move move) {
  // Getting info
  Square from = move.from;
  Square to = move.to;
  auto sq_idx = [](Square s) { return s.rank * 8 + s.file; };
  Piece moving_piece = mailbox_[sq_idx(from)];
  if (move.is_castling) {
    // Castling: the king moves two squares and the rook hops over it.
    int dir = move.to.file > move.from.file ? 1 : -1;
    pieces_[move.color][Piece::kKing] = 0;
    pieces_[move.color][Piece::kKing] = move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kKing;
    // Derive the rook's from and to squares on this side's back rank.
    Bitboard rank = move.color == Color::kWhite ? kRank1 : kRank8;
    std::uint8_t rank_num = move.color == Color::kWhite ? 0 : 7;
    if (dir == 1) {
      // Kingside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileH);
      pieces_[move.color][Piece::kRook] |= (rank & kFileF);
      mailbox_[rank_num * 8 + 7] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 5] = Piece::kRook;
    } else {
      // Queenside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileA);
      pieces_[move.color][Piece::kRook] |= (rank & kFileD);
      mailbox_[rank_num * 8 + 0] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 3] = Piece::kRook;
    }
  } else if (move.is_en_passant) {
    // En passant: move our pawn, then remove the captured pawn, which sits on
    // the same rank as `from` and the same file as `to`.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kPawn;
    Square captured_pawn = {move.from.rank, move.to.file};
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][Piece::kPawn] &= ~captured_pawn.SquareToU64();
    mailbox_[sq_idx(captured_pawn)] = Piece::kNumPieces;
  } else if (move.is_pawn_double_push) {
    // Double push: move the pawn and record the en passant target behind it.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kPawn;
  } else if (move.promotion.has_value()) {
    // Promotion (checked before captures, since a promotion can also capture).
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][*move.promotion] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = *move.promotion;
    if (move.captured.has_value()) {
      Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
      pieces_[other][*move.captured] &= ~move.to.SquareToU64();
    }
  } else if (move.captured.has_value()) {
    // Capture: move our piece first, then clear the captured piece.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = move.piece;
    // Remove the captured piece and its hash.
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][*move.captured] &= ~move.to.SquareToU64();
  } else {
    // Quiet move: only our piece moves.
    pieces_[move.color][move.piece] &= ~move.from.SquareToU64();
    pieces_[move.color][move.piece] |= move.to.SquareToU64();
    mailbox_[sq_idx(from)] = Piece::kNumPieces;
    mailbox_[sq_idx(to)] = move.piece;
  }
  // done, that should be it, to make a move, we shall test if we can remove
  // mailbox operations next
}

void HerodotusEngine::UndoMoveFast(Move move) {
  auto sq_idx = [](Square s) { return s.rank * 8 + s.file; };
  if (move.is_castling) {
    // Castling: move the king back, then the rook.
    pieces_[move.color][Piece::kKing] = 0;
    pieces_[move.color][Piece::kKing] = move.from.SquareToU64();

    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    mailbox_[sq_idx(move.from)] = Piece::kKing;

    Bitboard rank = move.color == Color::kWhite ? kRank1 : kRank8;
    std::uint8_t rank_num = move.color == Color::kWhite ? 0 : 7;
    int dir = move.to.file > move.from.file ? 1 : -1;

    if (dir == 1) {
      // Kingside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileF);
      pieces_[move.color][Piece::kRook] |= (rank & kFileH);
      mailbox_[rank_num * 8 + 5] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 7] = Piece::kRook;
    } else {
      // Queenside.
      pieces_[move.color][Piece::kRook] &= ~(rank & kFileD);
      pieces_[move.color][Piece::kRook] |= (rank & kFileA);
      mailbox_[rank_num * 8 + 3] = Piece::kNumPieces;
      mailbox_[rank_num * 8 + 0] = Piece::kRook;
    }
  } else if (move.is_en_passant) {
    // En passant: put our pawn back and restore the captured pawn.
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    mailbox_[sq_idx(move.from)] = Piece::kPawn;

    Square captured_pawn = {move.from.rank, move.to.file};
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][Piece::kPawn] |= captured_pawn.SquareToU64();
    mailbox_[sq_idx(captured_pawn)] = Piece::kPawn;
  } else if (move.is_pawn_double_push) {
    // Double push: put the pawn back; the en passant target came from the
    // memento.
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    mailbox_[sq_idx(move.from)] = Piece::kPawn;
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
  } else if (move.promotion.has_value()) {
    // Promotion: restore the pawn and remove the promoted piece.
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    pieces_[move.color][*move.promotion] &= ~move.to.SquareToU64();
    mailbox_[sq_idx(move.from)] = Piece::kPawn;
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
    if (move.captured.has_value()) {
      Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
      pieces_[other][*move.captured] |= move.to.SquareToU64();
      mailbox_[sq_idx(move.to)] = *move.captured;
    }
  } else if (move.captured.has_value()) {
    // Capture: put our piece back, then restore the captured piece.
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    mailbox_[sq_idx(move.from)] = move.piece;
    mailbox_[sq_idx(move.to)] = *move.captured;

    // Restore the captured piece and its hash.
    Color other = move.color == Color::kWhite ? Color::kBlack : Color::kWhite;
    pieces_[other][*move.captured] |= move.to.SquareToU64();
  } else {
    // Quiet move: put our piece back.
    pieces_[move.color][move.piece] |= move.from.SquareToU64();
    pieces_[move.color][move.piece] &= ~move.to.SquareToU64();
    mailbox_[sq_idx(move.from)] = move.piece;
    mailbox_[sq_idx(move.to)] = Piece::kNumPieces;
  }
}

// Generates pseudo-legal moves, then filters out the ones that leave the king
// in check.
std::vector<Move> HerodotusEngine::GenerateAllLegalMoves() {
  std::vector<Move> pseudo_legal;
  move_gen::GeneratePseudoLegalMoves(*this, pseudo_legal);
  return move_gen::PseudoToLegalMoves(*this, pseudo_legal);
}

// Finds a move, and returns as UCI string.
std::string HerodotusEngine::RequestMove() {
  std::optional<Move> move = search_engine::Search(*this);
  if (move.has_value()) {
    return (*move).ToUci();
  }
  return "";
}

void HerodotusEngine::ReceiveMove(std::string uci) {
  if (uci.size() < 4) {
    return;  // or report error
  }

  Move parsed = Move::FromUci(uci, game_state_.active_color, mailbox_,
                              white_pieces(), black_pieces());
  for (const Move& legal : GenerateAllLegalMoves()) {
    if (legal.from.SquareToIndex() == parsed.from.SquareToIndex() &&
        legal.to.SquareToIndex() == parsed.to.SquareToIndex() &&
        legal.promotion == parsed.promotion) {
      MakeMove(legal);
      return;
    }
  }
}

int HerodotusEngine::EvaluateBoardPosition() const {
  return board_evaluation::EvaluateCurrentPosition(*this);
}
