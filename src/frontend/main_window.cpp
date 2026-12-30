#include "main_window.hpp"

#include <QtConcurrent/QtConcurrentRun>
#include <QHBoxLayout>
#include <QWidget>

#include "engine_adapter.hpp"

// NOTE: Sync engine state from the UI via FEN (game_.board_fen() ->
// HerodotusEngine::LoadFen()). This keeps positions consistent but resets
// Herodotus repetition history, so threefold-repetition detection on the
// engine side will miss repetitions across moves.

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  setWindowTitle("Pithos");

  QWidget* central = new QWidget(this);
  setCentralWidget(central);

  QHBoxLayout* layout = new QHBoxLayout(central);
  layout->setSpacing(0);
  layout->setContentsMargins(0, 0, 0, 0);

  board_ = new BoardWidget(game_, this);
  panel_ = new SidePanel(game_, this);

  layout->addWidget(board_);
  layout->addWidget(panel_);

  // connecting signals and slots stuff
  connect(panel_, &SidePanel::GameStateChanged, board_, &BoardWidget::Refresh);
  connect(panel_, &SidePanel::GameStateChanged, this, [this]() { RefreshUi(); });
  connect(board_, &BoardWidget::GameStateChanged, this, [this]() { RefreshUi(); });
  connect(board_, &BoardWidget::GameStateChanged, this,
          &MainWindow::MaybePlayEngineBackendMove);
  connect(panel_, &SidePanel::EngineModeChanged, this,
          &MainWindow::SetEngineMode);
  connect(panel_, &SidePanel::ResetRequested, this,
          &MainWindow::HandleResetRequested);
  connect(panel_, &SidePanel::UndoRequested, this,
          &MainWindow::HandleUndoRequested);
  connect(board_, &BoardWidget::ResetRequested, this,
          &MainWindow::HandleResetRequested);
  connect(board_, &BoardWidget::UndoRequested, this,
          &MainWindow::HandleUndoRequested);
  connect(&engine_watcher_, &QFutureWatcher<std::optional<std::string>>::finished,
          this, &MainWindow::OnEngineMoveReady);

  setFixedSize(sizeHint());
  RefreshUi();
}

bool MainWindow::IsEngineTurn() const {
  if (engine_mode_ == SidePanel::EngineMode::kEngineVsEngine) {
    return true;
  }
  if (engine_mode_ == SidePanel::EngineMode::kHumanVsHuman ||
      game_.result() != GameResult::kOngoing) {
    return false;
  }
  const bool engine_is_white =
      (engine_mode_ == SidePanel::EngineMode::kPlayAsBlack);
  return game_.is_white_turn() == engine_is_white;
}

void MainWindow::RefreshUi() {
  board_->SetInteractionEnabled(!engine_thinking_ && !IsEngineTurn());
  board_->Refresh();
  panel_->Refresh(engine_mode_ != SidePanel::EngineMode::kHumanVsHuman,
                 engine_thinking_, IsEngineTurn());
}

void MainWindow::SetEngineMode(SidePanel::EngineMode mode) {
  ++engine_request_id_;  // invalidate any in-flight engine result
  engine_mode_ = mode;
  game_.Reset();
  engine_thinking_ = false;
  RefreshUi();
  MaybePlayEngineBackendMove();
}

void MainWindow::HandleResetRequested() {
  ++engine_request_id_;  // invalidate any in-flight engine result
  game_.Reset();
  engine_thinking_ = false;
  RefreshUi();
  MaybePlayEngineBackendMove();
}

void MainWindow::HandleUndoRequested() {
  if (!game_.can_undo()) {
    return;
  }

  ++engine_request_id_;  // invalidate any in-flight engine result
  if (engine_mode_ == SidePanel::EngineMode::kHumanVsHuman) {
    game_.UndoBackendMove();
  } else if (IsEngineTurn()) {
    // Engine's turn (e.g. engine opened as white): undo its ply, then replay.
    game_.UndoBackendMove();
  } else {
    // Human's turn in engine mode: undo human ply + engine reply when present.
    game_.UndoBackendMove();
    if (game_.can_undo() && IsEngineTurn()) {
      game_.UndoBackendMove();
    }
  }

  engine_thinking_ = false;
  RefreshUi();
  MaybePlayEngineBackendMove();
}

void MainWindow::MaybePlayEngineBackendMove() {
  if (engine_watcher_.isRunning() || engine_thinking_ || !IsEngineTurn()) {
    RefreshUi();
    return;
  }

  engine_thinking_ = true;
  active_engine_request_id_ = ++engine_request_id_;
  const std::string fen = game_.board_fen();
  RefreshUi();

  // Run search off the UI thread. Only the UCI string crosses back to UI.
  engine_watcher_.setFuture(
      QtConcurrent::run([fen]() { return RequestHerodotusBackendMoveUci(fen); }));
}

void MainWindow::OnEngineMoveReady() {
  const quint64 request_id = active_engine_request_id_;
  const auto reply = engine_watcher_.result();
  // Ignore stale results (reset/undo/mode change invalidated this request).
  if (request_id != engine_request_id_) {
    return;
  }

  if (!engine_thinking_) {
    return;
  }

  engine_thinking_ = false;
  if (IsEngineTurn() && reply.has_value()) {
    game_.SubmitBackendMove(*reply);
  }
  RefreshUi();
  MaybePlayEngineBackendMove();
}
