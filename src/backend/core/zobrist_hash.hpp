#pragma once
#include <cstdint>

#include "square.hpp"

class BackendZobristHash {
private:
  static bool initialised;
  static constexpr int kNumPieces = 12;
  static constexpr int kNumBackendSquares = 64;

  static uint64_t piece_square_table[kNumBackendSquares][kNumPieces];
  static uint64_t white_to_move;
  static uint64_t castling_rights[16];
  static uint64_t en_passant_files[8];

  /**
   * @brief returns the index of the piece int [0, kNumPieces).
   * Pawn: white -> 0, black -> 6
   * Knight: white -> 1, black -> 7
   * Bishop: white -> 2, black -> 8
   * Rook: white -> 3, black -> 9
   * Queen: white -> 4, black -> 10
   * King: white -> 5, black -> 11
   */
  static int piece_index(char symbol);

public:
  /**
  * @brief initialises the hash values for each piece, the castling rights 
  * possibilities and enPassant files witha random uint16_t
  */
  static void Initialise();

  // Getters for each of the possible hashes for XOR-ing
  static uint64_t piece_hash(char symbol, BackendSquare sq);
  static uint64_t castling_hash(bool white_king_side, bool white_queen_side,
                                bool black_king_side, bool black_queen_side);
  static uint64_t en_passant_hash(BackendSquare ep_target);
  static uint64_t to_move_hash(bool is_white);
};
