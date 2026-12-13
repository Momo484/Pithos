---
module: Herodotus
section: utils
source: src/engines/herodotus/utils/bitboard_tables.cpp
status: documented
---

# bitboard_tables.cpp

## Overview

Due to the compile-time declaration of all tables defined in [[bitboard_tables.hpp]], this file is left largely empty. All attack tables and helper bitboards are generated at compile time and embedded directly into the header.
