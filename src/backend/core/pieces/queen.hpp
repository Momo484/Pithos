#pragma once
#include "piece.hpp"

class Queen : public Piece {
private:
  static const std::vector<std::pair<int, int>> kDirs;

public:
  Queen(bool is_white);

  ~Queen() override;

  std::vector<Move> legal_moves(const Board& board, Square position) override;
};
