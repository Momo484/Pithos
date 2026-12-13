#include <chrono>
#include <iostream>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "../core/board.hpp"
#include "../core/move.hpp"

// 1. The Recursive Perft Function
uint64_t RunPerft(Board& board, int depth, bool is_white_turn) {
  if (depth == 0) {
    return 1ULL;
  }

  uint64_t nodes = 0;
  const std::vector<Move>& moves = board.GenerateAllLegalMoves(is_white_turn);

  for (const Move& move : moves) {
    board.MakeMove(move);
    nodes += RunPerft(board, depth - 1, !is_white_turn);
    board.UndoMove();
  }

  return nodes;
}

// 2. The Benchmarking Wrapper
void RunPerftWithTiming(int depth, uint64_t expected_nodes) {
  Board board;
  bool is_white_turn = true;

  // Start the clock
  auto start_time = std::chrono::high_resolution_clock::now();

  // Run the computation
  uint64_t actual_nodes = RunPerft(board, depth, is_white_turn);

  // Stop the clock
  auto end_time = std::chrono::high_resolution_clock::now();

  std::chrono::duration<double, std::ratio<1>> time_span =
      end_time - start_time;
  double seconds = time_span.count();

  // Calculate Nodes Per Second (NPS)
  uint64_t nps =
      (seconds > 0.0) ? static_cast<uint64_t>(actual_nodes / seconds) : 0;

  std::cout << "Depth: " << depth << " | Nodes: " << actual_nodes
            << " | Time: " << seconds << "s"
            << " | NPS: " << nps << "\n";

  // Catch2 Assertion
  REQUIRE(actual_nodes == expected_nodes);
}

// 3. The Catch2 Test Cases
TEST_CASE("Perft: Starting Position", "[perft]") {
  std::cout << "\n--- Starting Position Perft ---\n";

  SECTION("Depth 1") { RunPerftWithTiming(1, 20); }
  SECTION("Depth 2") { RunPerftWithTiming(2, 400); }
  SECTION("Depth 3") { RunPerftWithTiming(3, 8902); }
  SECTION("Depth 4") { RunPerftWithTiming(4, 197281); }
  SECTION("Depth 5") { RunPerftWithTiming(5, 4865609); }
}
