---
module: Herodotus
section: search_engine
source: src/engines/herodotus/search_engine.cpp
status: documented
---

# search_engine.cpp

## Overview
This contains the implementation of the search engine.
## Structure
```cpp
std::optional<Move> Search(HerodotusEngine& engine)
```
-> This is the main access point for the search engine, it contains the root level search implementation, calling the alpha-beta function to continue at depth.
```cpp
int Negamax(HerodotusEngine& engine, int depth)
```
-> This is a unused function, with the old Negamax search implementation, it is no longer used in the root level search
```cpp
int AlphaBeta(HerodotusEngine& engine, int depth, int alpha, int beta) {
```
-> This is the alpha beta pruning search function, called at the root level by search.
## Design notes
