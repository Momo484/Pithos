#pragma once
#include <array>
#include <utility>

#include "piece.hpp"

class Rook : public Piece {
private:
  inline static constexpr std::array<std::pair<int, int>, 4> kDirs = {
      {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

public:
  Rook(bool is_white);

  ~Rook() override;

  std::vector<Move> legal_moves(const Board& board, Square position) override;
};
