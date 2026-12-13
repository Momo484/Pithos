#pragma once

#include <vector>

#include "types/bitboard.hpp"
#include "types/game_state.hpp"
#include "types/move.hpp"
#include "types/types.hpp"

namespace move_gen {

// Generates all pseudo-legal pawn moves for `side`: single and double pushes,
// diagonal captures, promotions (all four pieces per destination), and en
// passant. `all` is only used for the empty-square checks on pushes; captures
// record the captured piece from `mailbox`.
void GeneratePawnMoves(const PositionBitboards& pieces, const Mailbox& mailbox,
                       Bitboard friendly, Bitboard enemy, Bitboard all,
                       Color side, const GameState& state,
                       std::vector<Move>& out);
}  // namespace move_gen
