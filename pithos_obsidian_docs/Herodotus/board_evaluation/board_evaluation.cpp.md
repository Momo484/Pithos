---
module: Herodotus
section: board_evaluation
source: src/engines/herodotus/board_evaluation/board_evaluation.cpp
status: stub
---
# board_evaluation.cpp

## Overview
This file contains the implementation logic for board evaluation.
## Structure
```cpp
double EvaluateCurrentPosition(const HerodotusEngine &engine)
```
- This function is the core of the board evaluation and will be the API/calling point for the search function. Given the board state (will be incrementally updated)
	- It counts the piece differences
	- Counts doubled, isolated, blocked pawn differences. 
- It returns a nega-max based score of the position.
```cpp
int CountDoubledPawns(const HerodotusEngine &engine, Color color)
```
- The logic powering this function is to
	- for each file count the number of pawns (of the specified colour), and return the sum of pawns on each file minus 1 (top pawn not counted as doubled), if only one pawn, then add 0.
```cpp
int CountIsolatedPawns(const HerodotusEngine &engine, Color color) {
```
- The logic:
	- For every file, check if the west and east files are devoid of pawns, if so add the number of pawns on the current file as isolated.
```cpp
int CountBlockedPawns(const HerodotusEngine &engine, Color color) {
```
- The logic:
	- Calculate the advanced position of every pawn (for the colour), then return the number of intersections. This means move all pawns forward, then bitwise and the pawns with all pieces, remaining pawns are blocked.









## Design notes
- `EvaluateCurrentPosition` does not yet include legal-move counts as part of scoring; that is planned for when the search function is built.
