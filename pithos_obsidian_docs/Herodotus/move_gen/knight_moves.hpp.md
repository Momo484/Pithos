---
module: Herodotus
section: move_gen
source: src/engines/herodotus/move_gen/knight_moves.hpp
status: documented
---

# knight_moves.hpp

## Overview

This file contains the function prototype for generating all possible knight moves on the chessboard using precomputed attack tables for efficiency.

## Structure

### `GenerateKnightMoves`

```cpp
void GenerateKnightMoves(
    const PositionBitboards &pieces,      // Bitboard representation of all pieces on the board
    const Mailbox &mailbox,                // Stores piece information per square (for captured piece)
    Bitboard friendly,                     // Bitboard of friendly pieces (excluded from moves)
    Bitboard enemy,                        // Bitboard of enemy pieces (captures allowed here)
    Color side,                            // Which color's knight moves to generate
    std::vector<Move> &out                 // Output vector to store generated moves
);
```

**Purpose:** Iterates through all knights of the specified color and generates all legal moves (non-captures and captures) by consulting precomputed knight attack tables.

See [[knight_moves.cpp]] for implementation details.

## Design notes

- The mailbox is in the signature for captures — `mailbox[capture_idx]` gives the captured piece type in O(1) rather than scanning the enemy bitboards. Everything else is passed as plain bitboards, so this file has no dependency on the engine class.
- Attacks come from the constexpr knight attack table in [[bitboard_tables.hpp]], generated at compile time, so there is zero runtime cost to working out where a knight can move.
