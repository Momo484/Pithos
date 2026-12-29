---
module: Herodotus
section: search_engine
source: src/engines/herodotus/search_engine.hpp
status: documented
---

# search_engine.hpp

## Overview
This purely contains the function prototypes for the search engine moves
## Structure
```cpp
namespace search_engine {
std::optional<Move> Search(HerodotusEngine &engine);
// The depth parameter allows us the restrict the depth of a search
// it get's decremented once for recursion.
int Negamax(HerodotusEngine& engine, int depth);
int AlphaBeta(HerodotusEngine& engine, int depth, int alpha, int beta);
}  // namespace search_engine
```
## Design notes
Nothing really to note other than, every function here is a friend of the HerodotusEngine class, so it has access to the private members of the engine.