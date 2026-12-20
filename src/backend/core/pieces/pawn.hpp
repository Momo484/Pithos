#pragma once
#include <vector>

#include "piece.hpp"

class Pawn : public Piece {
private:
public:
  Pawn(bool white);

  // Override the base destructor
  ~Pawn() override;

  // pseudo legal move generation.
  std::vector<BackendMove> legal_moves(const Board& board, BackendSquare position) override;
};
