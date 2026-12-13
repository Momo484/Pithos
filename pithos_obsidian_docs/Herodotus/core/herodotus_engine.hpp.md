---
module: Herodotus
section: core
source: src/engines/herodotus/core/herodotus_engine.hpp
status: stub
---
# herodotus_engine.hpp
## Overview
This is the header file for the Herodotus engine class, which is the main class for the engine, it contains the information pertaining the board state and the functions required to make, undo, and generate moves. 
## Structure
### Misc declaration
```cpp
namespace move_gen {
void GeneratePseudoLegalMoves(HerodotusEngine &engine, std::vector<Move> &out);
bool is_king_checked(HerodotusEngine &engine, Color side);
std::vector<Move> PseudoToLegalMoves(HerodotusEngine &engine,
                                     const std::vector<Move> pseudo_legal_moves);

bool ValidateMove(HerodotusEngine &engine, Move move);

} // namespace move_gen
```
-> This defines a namespace prior to use, this specifically is used for move generation. The functions defined here are friend functions that have access to the private state contained in the engine.
### Data Members
```cpp
PositionBitboards pieces_;
```
-> This is a critical part to the engine, this holds all the bitboards for all the pieces, see [[types.hpp]] for a description.
```cpp
GameState game_state_;
```
-> This holds the current game state. Whose turn, castling rights, move counters, etc. See [[game_state.hpp]] for more info.
```cpp
std::stack<BoardMemento> history_;
```
-> This is the history stack, it holds board mementos in order of previous board states, see [[board_memento.hpp]] for info in whats containe.
```cpp
Mailbox mailbox_;
```
->  The mailbox, holding what piece is in which position. See [[types.hpp]] for more info.
```cpp
  friend void move_gen::GeneratePseudoLegalMoves(HerodotusEngine &engine,
                                                std::vector<Move> &);
  friend bool move_gen::is_king_checked(HerodotusEngine &engine, Color side);
  friend std::vector<Move>
  move_gen::PseudoToLegalMoves(HerodotusEngine &engine,
                     const std::vector<Move> pseudo_legal_moves);

  friend bool move_gen::ValidateMove(HerodotusEngine &engine, Move move);
```
-> here the friend functions are declared, see [[move_gen.hpp]] for info on these functions, and [[move_gen.cpp]] for implementation details.
```cpp
uint64_t zobrist_hash_ = 0;
```
-> This is the zobrist hash for the engine. See [[zobrist_hash.hpp]] for more info.
```cpp
std::unordered_map<uint64_t, int> board_state_hash_count_;
```
-> This data member holds a count for every time a particular zobrist hash has been seen, essentially holding count for 3 move repetition.
### Private methods
```cpp
  Bitboard white_pieces() const;
  Bitboard black_pieces() const;
  Bitboard all_pieces() const;
```
-> This are self explanatory getters.
```cpp 
void SyncMailbox();
void InitialiseHash();
void SetupStartingPosition();
void ClearBoard();
```
-> These are function prototypes, explained in [[herodotus_engine.cpp]].
### Public methods
```cpp 
  void Initialise();
  void PrintBoardState();
  void MakeMove(Move move);
  void UndoMove();
  std::vector<Move> GenerateAllLegalMoves();
  void LoadFen(const std::string &fen);
```
-> These are function prototypes available to the public, see [[herodotus_engine.cpp]] for implementation details.
### Public Accessors
```cpp
  const GameState &game_state() const { return game_state_; }
  uint64_t zobrist_hash() const { return zobrist_hash_; }
  const Mailbox &mailbox() const { return mailbox_; }
  Bitboard piece_bitboard(Color color, Piece piece) const {
    return pieces_[color][piece];
  }
  std::size_t history_size() const { return history_.size(); }
```
-> accessors, pretty self explanatory.
## Design notes
- For Zobrist hashing, the full make move and undo move contribute, while fast versions will not. Also threefold repetition is not checked yet.
