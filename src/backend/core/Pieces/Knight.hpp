#pragma once
#include <vector>

#include "Piece.hpp"

class Knight : public Piece {
private:
  static const std::vector<std::pair<int, int>> moveOffsets;

public:
  Knight(bool white);

  // Override the base destructor
  ~Knight() override;

  // pseudo legal move generation.
  std::vector<Move> getLegalMoves(const Board& board, Square position) override;
};
