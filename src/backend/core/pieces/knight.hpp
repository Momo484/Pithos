#pragma once
#include <array>
#include <utility>
#include <vector>

#include "piece.hpp"

class Knight : public Piece {
private:
  inline static constexpr std::array<std::pair<int, int>, 8> kMoveOffsets = {
      {{2, 1}, {2, -1}, {-2, 1}, {-2, -1}, {1, 2}, {1, -2}, {-1, 2}, {-1, -2}}};

public:
  Knight(bool white);

  // Override the base destructor.
  ~Knight() override;

  // Pseudo-legal move generation.
  std::vector<Move> legal_moves(const Board& board, Square position) override;
};
