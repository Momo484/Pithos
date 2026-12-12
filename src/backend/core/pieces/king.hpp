#pragma once
#include "piece.hpp"

class King : public Piece {
private:
  static const std::vector<std::pair<int, int>> kDirs;

public:
  King(bool is_white);

  ~King() override;

  std::vector<Move> legal_moves(const Board& board, Square position) override;
};
