#include "game.hpp"

#include <cctype>
#include <iostream>
#include <unordered_set>

Game::Game() {}

void Game::UpdateResult() {
  // here we check what state the game is currently at
  // the board is responsible for determining if is a stalemate, 50 move rule
  // and 3 move rule or a checkmate

  auto legal = board_.GenerateAllLegalBackendMoves(white_turn_);
  bool king_in_check = board_.is_king_checked(white_turn_);
  if (legal.empty()) {
    if (king_in_check) {
      result_ = white_turn_ ? GameResult::kBlackWins : GameResult::kWhiteWins;
      return;
    } else {
      // stale mate situation
      result_ = GameResult::kDraw;
      return;
    }
  }

  // we leave the 50 move for later.
  if (board_.CheckThreeFoldRepitition()) {
    result_ = GameResult::kDraw;
    return;
  }

  // in all other cases for now, game result goes back to ongoing
  // This came to being important, once undo's were allowed.
  result_ = GameResult::kOngoing;
}

bool Game::SubmitBackendMove(const std::string& uci) {
  if (result_ != GameResult::kOngoing) {
    return false;
  }

  // uci is purely, square to square, and promo piece appending if it wants it
  BackendSquare from = {uci[0] - 'a', uci[1] - '1'};
  BackendSquare to = {uci[2] - 'a', uci[3] - '1'};
  char promo = uci.size() == 5 ? uci[4] : 0;

  // get all of the legal moves for the white pieces
  // this is kinda slow and over built rn, ill fix it later.
  auto legal = board_.GenerateAllLegalBackendMoves(white_turn_);

  // Find any move that matches the start and end square, this should be unique,
  // as the start square is unique, it also has to match the promotion tho if
  // the uci is a promotion asking move.
  auto it = std::find_if(legal.begin(), legal.end(), [&](const BackendMove& m) {
    const bool promo_matches =
        (promo == 0) ||
        (std::tolower(static_cast<unsigned char>(m.promotion_piece())) ==
         std::tolower(static_cast<unsigned char>(promo)));
    return m.from() == from && m.to() == to && promo_matches;
  });

  // if that move has not been found then we return false.
  if (it == legal.end()) {
    return false;
  }
  // otherwise we make the move. it is guarenteed to be legal.
  board_.MakeBackendMove(*it);
  white_turn_ = !white_turn_;
  UpdateResult();
  std::cout << uci << std::endl;
  return true;
}

void Game::UndoBackendMove() {
  white_turn_ = !white_turn_;
  board_.UndoBackendMove();
  UpdateResult();
}

std::unordered_set<BackendSquare, BackendSquareHash> Game::legal_destinations(BackendSquare from) {
  const auto legal = board_.GenerateAllLegalBackendMoves(white_turn_);
  std::unordered_set<BackendSquare, BackendSquareHash> destinations;
  for (const BackendMove& m : legal) {
    if (m.from() == from) {
      destinations.insert(m.to());
    }
  }
  return destinations;
}

char Game::square(int file, int rank) const {
  return board_.square({file, rank});
}

void Game::Reset() {
  board_.SetupStartingPosition();
  white_turn_ = true;
  result_ = GameResult::kOngoing;
}
