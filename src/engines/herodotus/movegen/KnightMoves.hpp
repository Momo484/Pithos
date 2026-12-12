#pragma once

#include <vector>

#include "types/Bitboard.hpp"
#include "types/Move.hpp"
#include "types/Types.hpp"

namespace move_gen {

// Generates all pseudo-legal knight moves for `side` from the precomputed
// knight attack table. Friendly squares are filtered out of the destinations;
// captures record the captured piece from `mailbox`.
void GenerateKnightMoves(const PositionBitboards& pieces,
                         const Mailbox& mailbox, Bitboard friendly,
                         Bitboard enemy, Color side, std::vector<Move>& out);
}  // namespace move_gen
