---
module: Herodotus
section: move_gen
source: src/engines/herodotus/move_gen/move_gen.hpp
status: documented
---

# move_gen.hpp

## Overview

This file simply prototypes the most important move generation functions. They live in the `move_gen` namespace, forward declaring the Herodotus Engine class from [[herodotus_engine.hpp]] rather than including it.

## Structure

This file contains 4 function prototypes:

- `GeneratePseudoLegalMoves` — Generates all pseudo-legal moves for the current position
- `is_king_checked` — Determines if a king of the specified color is under attack
- `PseudoToLegalMoves` — Filters pseudo-legal moves to only legal moves
- `ValidateMove` — Checks if a specific move is valid

All functions are explained in [[move_gen.cpp]].

## Design notes

This file contains function prototypes that the Herodotus Engine class declares as friends. I segmented the code in this way to prevent the Herodotus Engine cpp file from blowing up in size, segmenting away move generation logic. It needed the friend status to access private members of the engine, such as the mailbox, and such after being provided the engine by reference.
