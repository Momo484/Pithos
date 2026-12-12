#pragma once

#include "types/game_state.hpp"
#include "types/move.hpp"

struct BoardMemento {
  Move move;
  GameState state;
};
