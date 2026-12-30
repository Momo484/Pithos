#pragma once

#include <optional>
#include <string>

// Runs Herodotus on the given FEN and returns the chosen move as UCI
// (e.g. "e2e4"), or nullopt if there is no legal move.
// NOTE: The engine is constructed from FEN each time for position consistency,
// which resets its internal repetition history (threefold repetition may be
// missed across moves on the engine side).
std::optional<std::string> RequestHerodotusBackendMoveUci(const std::string& fen);

// Evaluates the given FEN and returns centipawns from White's perspective
// (positive = White better, negative = Black better).
int EvaluateHerodotusPositionCp(const std::string& fen);
