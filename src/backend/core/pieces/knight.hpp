#pragma once
#include <array>
#include <utility>
#include <vector>

#include "piece.hpp"

class Knight : public Piece {
private:
  inline static constexpr std::array<std::pair<int, int>, 8> kBackendMoveOffsets = {
      {{2, 1}, {2, -1}, {-2, 1}, {-2, -1}, {1, 2}, {1, -2}, {-1, 2}, {-1, -2}}};

public:
  Knight(bool white);

  // Override the base destructor.
  ~Knight() override;

  // Pseudo-legal move generation.
  std::vector<BackendMove> legal_moves(const Board& board, BackendSquare position) override;
};
