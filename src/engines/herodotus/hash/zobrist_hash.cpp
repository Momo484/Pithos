#include "zobrist_hash.hpp"

#include <cctype>
#include <random>
#include <unordered_set>

// Fills the Zobrist tables declared in ZobristHash.hpp and serves their
// values through the getters.

// Static member definitions.
bool ZobristHash::initialised = false;
std::array<std::array<uint64_t, ZobristHash::kNumPieces>,
           ZobristHash::kNumSquares>
    ZobristHash::piece_square_table;
uint64_t ZobristHash::white_to_move;
std::array<uint64_t, 16> ZobristHash::castling_rights;
std::array<uint64_t, 8> ZobristHash::en_passant_files;

int ZobristHash::piece_index(char symbol) {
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

void ZobristHash::Initialise() {
  if (initialised) {
    return;
  }

  // Use a fixed seed for reproducible, deterministic hash generation across
  // runs.
  std::mt19937_64 rng(0xDEADBEEF);
  std::uniform_int_distribution<uint64_t> dist;
  std::unordered_set<uint64_t> used_hashes;

  // Unique random values for every piece on every square (64 x 12 = 768).
  uint64_t hash = dist(rng);
  for (auto& row : piece_square_table) {
    for (auto& val : row) {
      while (used_hashes.count(hash)) {
        hash = dist(rng);
      }
      val = hash;
      used_hashes.insert(hash);
    }
  }

  // Unique value for the side-to-move indicator.
  while (used_hashes.count(hash)) {
    hash = dist(rng);
  }
  white_to_move = hash;
  used_hashes.insert(hash);

  // Unique values for all 16 castling rights configurations.
  for (auto& val : castling_rights) {
    while (used_hashes.count(hash)) {
      hash = dist(rng);
    }
    val = hash;
    used_hashes.insert(hash);
  }

  // Unique values for each en passant file.
  for (auto& val : en_passant_files) {
    while (used_hashes.count(hash)) {
      hash = dist(rng);
    }
    val = hash;

    used_hashes.insert(hash);
  }

  initialised = true;
}

uint64_t ZobristHash::piece_hash(Piece piece, Color piece_color, Square sq) {
  int piece_idx = piece;
  if (piece_idx > 5) {
    return 0;
  }

  if (piece_color == Color::kBlack) {
    // Black pieces occupy indices 6-11.
    piece_idx += 6;
  }

  int square_idx = sq.rank * 8 + sq.file;
  if (square_idx < 0 || square_idx >= kNumSquares) {
    return 0;
  }

  return piece_square_table[square_idx][piece_idx];
}

uint64_t ZobristHash::castling_hash(bool white_king_side, bool white_queen_side,
                                    bool black_king_side,
                                    bool black_queen_side) {
  // Encode the castling rights as a 4-bit index.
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

uint64_t ZobristHash::en_passant_hash(Square ep_target) {
  if (ep_target.file < 0 || ep_target.file >= 8) {
    return 0;
  }

  return en_passant_files[ep_target.file];
}

uint64_t ZobristHash::to_move_hash(Color color) {
  // Convention: the hash when it's white's turn, 0 for black's turn. Toggling
  // is done by XORing twice (once to clear, once to set).
  return color == Color::kWhite ? white_to_move : 0;
}
