---
module: Herodotus
section: types
source: src/engines/herodotus/types/board_memento.hpp
status: documented
---

# board_memento.hpp

## Overview

This is a simple struct that holds:

- `Move move` — The most recently played move.
- `GameState state` — The game state as it was *before* that move was applied.

## Structure

```cpp
struct BoardMemento {
    Move move;      // The most recently played move.
    GameState state; // The game state as it was before that move was applied.
};
```

Just the two fields above; no methods or extra logic.

## Design notes

`BoardMemento` is used to hold the move history of a chess game (the engine keeps a stack of them), which is critical for correctly restoring a previous game state — see `MakeMove`/`UndoMove` in the core engine. Note the struct is already comment-free in the source; see [[move.hpp]] and [[game_state.hpp]] for what the two fields contain.
