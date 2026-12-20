#pragma once
#include <array>
#include <utility>

#include "../square.hpp"
#include "piece.hpp"

class Bishop : public Piece {
private:
  inline static constexpr std::array<std::pair<int, int>, 4> kDirs = {
      {{1, 1}, {-1, 1}, {1, -1}, {-1, -1}}};

public:
  Bishop(bool is_white);

  ~Bishop() override;

  std::vector<BackendMove> legal_moves(const Board& board, BackendSquare position) override;
};
