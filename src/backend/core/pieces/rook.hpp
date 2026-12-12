#pragma once
#include "piece.hpp"

class Rook : public Piece {
private:
  static const std::vector<std::pair<int, int>> kDirs;

public:
  Rook(bool is_white);

  ~Rook() override;

  std::vector<Move> legal_moves(const Board& board, Square position) override;
};
