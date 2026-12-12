---
module: Herodotus
---

# Herodotus Engine

Hello! This is the landing page for the Herodotus Engine. I'm writing these obsidian docs to help myself keep track of the project, the design decisions I've made, and to quickly reference/understand code after stretches of not touching the project.

[[Getting Started]]

## Notes
The notes folder contains markdown files from previous uses of AI to refactor the codebase. I used AI during this project for tasks such as refactoring or making codebase-wide changes that I couldn't be bothered to do myself, such as changing all uses of raw arrays to std::array for safety and use with constexpr. I have done my best to understand all of the code that is written here, however, and written as much as I could myself (probably why the engine is so slow :)))

## Types
To start building our understanding of the project, it would probably be best to begin with the different types/structs that have been defined in this code base, roughly in dependency order:
[[bitboard.hpp]]
[[square.hpp]]
[[types.hpp]]
[[move.hpp]]
[[game_state.hpp]]
[[board_memento.hpp]]

## Utilities
Precomputed lookup tables and magic bitboard generation used by move generation.
[[bitboard_tables.hpp]]
[[bitboard_tables.cpp]]
[[magic_bitboards.hpp]]
[[magic_bitboards.cpp]]
[[magic_bitboards_(ai_refactor)]]

## Move generation
Pseudo-legal and legal move generation, split per piece type.
[[move_gen.hpp]]
[[move_gen.cpp]]
[[pawn_moves.hpp]]
[[pawn_moves.cpp]]
[[knight_moves.hpp]]
[[knight_moves.cpp]]
[[bishop_moves.hpp]]
[[bishop_moves.cpp]]
[[rook_moves.hpp]]
[[rook_moves.cpp]]
[[queen_moves.hpp]]
[[queen_moves.cpp]]
[[king_moves.hpp]]
[[king_moves.cpp]]

## Core
The engine class that owns the board, game state and move history.
[[herodotus_engine.hpp]]
[[herodotus_engine.cpp]]

## Hashing
Zobrist hashing for compact position identification.
[[zobrist_hash.hpp]]
[[zobrist_hash.cpp]]

## Entry point
[[main.cpp]]
