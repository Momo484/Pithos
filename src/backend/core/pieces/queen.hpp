#pragma once
#include <array>
#include <utility>

#include "piece.hpp"

class Queen : public Piece {
private:
  inline static constexpr std::array<std::pair<int, int>, 8> kDirs = {
      {{1, 0},
       {-1, 0},
       {0, 1},
       {0, -1},  // Rook directions.
       {1, 1},
       {1, -1},
       {-1, 1},
       {-1, -1}}};  // Bishop directions.

public:
  Queen(bool is_white);

  ~Queen() override;

  std::vector<BackendMove> legal_moves(const Board& board, BackendSquare position) override;
};
