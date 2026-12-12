#pragma once
#include <vector>

#include "Piece.hpp"

class Pawn : public Piece {
private:
public:
  Pawn(bool white);

  // Override the base destructor
  ~Pawn() override;

  // pseudo legal move generation.
  std::vector<Move> legal_moves(const Board& board, Square position) override;
};
