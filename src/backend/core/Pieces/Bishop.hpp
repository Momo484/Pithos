#pragma once
#include "../Square.hpp"
#include "Piece.hpp"

class Bishop : public Piece {
private:
  static const std::vector<std::pair<int, int>> kDirs;

public:
  Bishop(bool is_white);

  ~Bishop() override;

  std::vector<Move> legal_moves(const Board& board, Square position) override;
};
