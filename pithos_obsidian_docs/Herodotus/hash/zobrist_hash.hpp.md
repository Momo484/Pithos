---
module: Herodotus
section: hash
source: src/engines/herodotus/hash/zobrist_hash.hpp
status: stub
---
# zobrist_hash.hpp
## Overview
Zobrist hashing is a technique developed by Albert Zobrist and it is used in this chess engine for uniquely recording the board state at any given point in the chess match, this is important so that the engine can know when the 3 move repetition or such occurs.  This hpp file contains the static variable and function declarations implemented in [[zobrist_hash.cpp]]. 
## Structure
### Private
```cpp
static bool initialised;
```
-> This indicates weather the hash has been initialised during the engine startup. (probably could be removed).
```cpp
static constexpr int kNumPieces = 12
static constexpr int kNumSquares = 64
```
-> This is self explanatory. 
```cpp
static std::array<std::array<uint64_t, kNumPieces>, kNumSquares> piece_square_table;
```
-> This stores a unique random 64 bit hash for each combination of piece and square, effectively allowing for the encoding of every single board state in one 64 bit unsigned integer.
```cpp
static uint64_t white_to_move
```
-> Similar to the above, indicates which side's turn it is to move. 
```cpp
static std::array<uint64_t, 16> castling_rights;
static std::array<uint64_t, 8> en_passant_files;
```
-> Same philosophy to the two variables above.
```cpp
static int piece_index(char symbol);
```
-> Maps a piece character to its index, white is uppercase and occupies 0-5, black occupies 6-11
### Public 
```cpp
static void Initialise()
```
-> This initialises all tables with random values, it does not have any additional affects after it's first call. 
```cpp
static uint64_t piece_hash(Piece piece, Color piece_color, Square sq);
```
-> Given a piece, Color and square, this returns the hash value from the piece_square_table for XORing. 
```cpp
static uint64_t castling_hash(bool white_king_side, bool white_queen_side, bool black_king_side, bool black_queen_side);
static uint64_t en_passant_hash(Square ep_target);
static uint64_t to_move_hash(Color color);
```
-> Same idea as above.
## Design notes
- This implementation was largely made by AI, upon closer inspection I believe it is incorrect as it makes no attempt to ensure that each random number is unique from all others. 
	- I will be refactoring this soon, using a simple set to check for duplicates.