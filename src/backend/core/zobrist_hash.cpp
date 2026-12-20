#include "zobrist_hash.hpp"

#include <cctype>
#include <random>

bool BackendZobristHash::initialised = false;
uint64_t BackendZobristHash::piece_square_table[kNumBackendSquares][kNumPieces];
uint64_t BackendZobristHash::white_to_move;
uint64_t BackendZobristHash::castling_rights[16];
uint64_t BackendZobristHash::en_passant_files[8];

int BackendZobristHash::piece_index(char symbol) {
  switch (std::tolower(static_cast<unsigned char>(symbol))) {
    case 'p':
      return std::isupper(static_cast<unsigned char>(symbol)) ? 0 : 6;
    case 'n':
      return std::isupper(static_cast<unsigned char>(symbol)) ? 1 : 7;
    case 'b':
      return std::isupper(static_cast<unsigned char>(symbol)) ? 2 : 8;
    case 'r':
      return std::isupper(static_cast<unsigned char>(symbol)) ? 3 : 9;
    case 'q':
      return std::isupper(static_cast<unsigned char>(symbol)) ? 4 : 10;
    case 'k':
      return std::isupper(static_cast<unsigned char>(symbol)) ? 5 : 11;
    default:
      return -1;
  }
}

void BackendZobristHash::Initialise() {
  if (initialised) {
    return;
  }

  // It is currently fixed for reproducibility
  std::mt19937_64 rng(0xDEADBEEF);
  std::uniform_int_distribution<uint64_t> dist;

  // We give each piece square combination it's own random number for the hash
  // to XOR.
  for (int sq = 0; sq < kNumBackendSquares; ++sq) {
    for (int pc = 0; pc < kNumPieces; ++pc) {
      piece_square_table[sq][pc] = dist(rng);
    }
  }

  // similarly we give the other fields their own random number, that is
  // hopefully unique.
  white_to_move = dist(rng);

  for (int i = 0; i < 16; ++i) {
    castling_rights[i] = dist(rng);
  }

  for (int i = 0; i < 8; ++i) {
    en_passant_files[i] = dist(rng);
  }

  initialised = true;
}

uint64_t BackendZobristHash::piece_hash(char symbol, BackendSquare sq) {
  int piece_idx = BackendZobristHash::piece_index(symbol);
  if (piece_idx < 0) {
    return 0;
  }

  int square_idx = sq.y * 8 + sq.x;
  if (square_idx < 0 || square_idx >= kNumBackendSquares) {
    return 0;
  }
  return piece_square_table[square_idx][piece_idx];
}

uint64_t BackendZobristHash::castling_hash(bool white_king_side, bool white_queen_side,
                                    bool black_king_side,
                                    bool black_queen_side) {
  int idx = 0;
  if (white_king_side) {
    idx |= 0x1;
  }
  if (white_queen_side) {
    idx |= 0x2;
  }
  if (black_king_side) {
    idx |= 0x4;
  }
  if (black_queen_side) {
    idx |= 0x8;
  }
  return castling_rights[idx];
}

uint64_t BackendZobristHash::en_passant_hash(BackendSquare ep_target) {
  if (ep_target.x < 0 || ep_target.x >= 8) {
    return 0;
  }
  return en_passant_files[ep_target.x];
}

uint64_t BackendZobristHash::to_move_hash(bool is_white) {
  return is_white ? white_to_move : 0;
}
