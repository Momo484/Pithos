---
module: Herodotus
section: board_evaluation
source: src/engines/herodotus/board_evaluation/board_evaluation.hpp
status: stub
---
# BoardEvaluation hpp

## Overview
This file contains the function prototypes for the board evaluation section of the engine
## Structure
```cpp
double evaluationCurrentPosition(HerodotusEngine &engine);
```
This the the core function, using the current board state it returns a negamax score of the current position. Meaning from the current player's perspective.
```cpp
int countDoubledPawns(HerodotusEngine &engine, Color color);
int countIsolatedPawns(HerodotusEngine &engine, Color color);
int countBlockedPawns(HerodotusEngine &engine, Color color);
```
Does as indicated, uses bitboard logic to count pawns in that particular situation. 
## Design notes
- Used the Negamax system, I kinda forgot why, i think the search later on is more researched for this variant, it is essentially the same as minimax tho. 
- Currently this only uses what It sees from the current board state, which is ok, as the search algorithm is the important for 'seeing' into the future. However, I have not yet considered counting legal moves and tying that into the evaluation, we will see how that can be implemented later when writing the search.
## Next Steps
- We are going to use piece square tables to assign scores to position play in the board evaluation. This is going to be kept simple for now, this will likely make the engine worse at endgame, so we need to account for that at the later stages.