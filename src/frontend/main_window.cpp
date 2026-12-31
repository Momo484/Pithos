#include "main_window.hpp"

#include <QtConcurrent/QtConcurrentRun>
#include <QDebug>
#include <QHBoxLayout>
#include <QWidget>

// The UI keeps Game (Board) as its display/interaction state, but also mirrors
// accepted moves into a persistent HerodotusSession. The session keeps one
// HerodotusEngine alive across moves so TT/hash/repetition history persist.

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  setWindowTitle("Pithos");

  QWidget* central = new QWidget(this);
  setCentralWidget(central);

  QHBoxLayout* layout = new QHBoxLayout(central);
  layout->setSpacing(0);
  layout->setContentsMargins(0, 0, 0, 0);

  eval_bar_ = new EvalBar(this);
  eval_bar_->setVisible(false);  // optional; user can enable from side panel
  board_ = new BoardWidget(game_, this);
  panel_ = new SidePanel(game_, this);

  layout->addWidget(eval_bar_);
  layout->addWidget(board_);
  layout->addWidget(panel_);

  // connecting signals and slots stuff
  connect(panel_, &SidePanel::GameStateChanged, board_, &BoardWidget::Refresh);
  connect(panel_, &SidePanel::GameStateChanged, this, [this]() { RefreshUi(); });
  connect(board_, &BoardWidget::HumanMoveApplied, this,
          &MainWindow::OnHumanMoveApplied);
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
  connect(panel_, &SidePanel::EvalBarToggled, this,
          &MainWindow::SetEvalBarVisible);
  connect(&engine_watcher_, &QFutureWatcher<std::optional<std::string>>::finished,
          this, &MainWindow::OnEngineMoveReady);
  connect(&eval_watcher_, &QFutureWatcher<int>::finished, this,
          &MainWindow::OnEvalReady);

  setFixedSize(sizeHint());
  RefreshUi();
}

bool MainWindow::IsEngineTurn() const {
  if (game_.result() != GameResult::kOngoing ||
      engine_mode_ == SidePanel::EngineMode::kHumanVsHuman) {
    return false;
  }
  if (engine_mode_ == SidePanel::EngineMode::kEngineVsEngine) {
    return true;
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
  RequestEvaluation();
}

void MainWindow::SetEngineMode(SidePanel::EngineMode mode) {
  ++engine_request_id_;  // invalidate any in-flight engine result
  ++eval_request_id_;    // invalidate any in-flight eval
  engine_mode_ = mode;
  game_.Reset();
  engine_session_.Reset();
  engine_thinking_ = false;
  RefreshUi();
  MaybePlayEngineBackendMove();
}

void MainWindow::HandleResetRequested() {
  ++engine_request_id_;  // invalidate any in-flight engine result
  ++eval_request_id_;
  game_.Reset();
  engine_session_.Reset();
  engine_thinking_ = false;
  RefreshUi();
  MaybePlayEngineBackendMove();
}

void MainWindow::HandleUndoRequested() {
  if (!game_.can_undo()) {
    return;
  }

  ++engine_request_id_;  // invalidate any in-flight engine result
  ++eval_request_id_;
  if (engine_mode_ == SidePanel::EngineMode::kHumanVsHuman) {
    game_.UndoBackendMove();
    engine_session_.Undo();
  } else if (IsEngineTurn()) {
    // Engine's turn (e.g. engine opened as white): undo its ply, then replay.
    game_.UndoBackendMove();
    engine_session_.Undo();
  } else {
    // Human's turn in engine mode: undo human ply + engine reply when present.
    game_.UndoBackendMove();
    engine_session_.Undo();
    if (game_.can_undo() && IsEngineTurn()) {
      game_.UndoBackendMove();
      engine_session_.Undo();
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
  RefreshUi();

  // Run search off the UI thread on the persistent engine session. Only the
  // UCI string crosses back to the UI.
  engine_watcher_.setFuture(QtConcurrent::run(
      [this]() { return engine_session_.RequestMoveUci(); }));
}

void MainWindow::OnHumanMoveApplied(const std::string& uci) {
  if (!engine_session_.ApplyUci(uci)) {
    qWarning() << "Human move rejected by Herodotus session:"
               << QString::fromStdString(uci);
    engine_session_.SyncFromFen(game_.board_fen());
  }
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
  if (IsEngineTurn()) {
    if (!reply.has_value()) {
      qWarning() << "Herodotus returned no move; fen ="
                 << QString::fromStdString(game_.board_fen());
      RefreshUi();
      return;  // Stop retry loop; position/movegen mismatch or terminal state.
    }
    const bool applied = game_.SubmitBackendMove(*reply);
    if (!applied) {
      qWarning() << "Engine move rejected by backend:"
                 << QString::fromStdString(*reply)
                 << "result =" << static_cast<int>(game_.result())
                 << "white_turn =" << game_.is_white_turn()
                 << "fen =" << QString::fromStdString(game_.board_fen());
      RefreshUi();
      return;  // Stop retry loop; backend/engine legality mismatch.
    }
    if (!engine_session_.ApplyUci(*reply)) {
      qWarning() << "Backend move rejected by Herodotus session:"
                 << QString::fromStdString(*reply);
      engine_session_.SyncFromFen(game_.board_fen());
    }
  }

  RefreshUi();
  MaybePlayEngineBackendMove();
}

void MainWindow::SetEvalBarVisible(bool visible) {
  eval_bar_->setVisible(visible);
  if (visible) {
    RequestEvaluation();
  }
  adjustSize();
  setFixedSize(sizeHint());
}

void MainWindow::RequestEvaluation() {
  if (!eval_bar_->isVisible()) {
    return;
  }
  if (eval_watcher_.isRunning()) {
    // Mark stale and let the current one finish; a fresh request will be made by caller flow if needed.
    // Simpler: just schedule a new request with a new id; ignore stale result.
  }
  active_eval_request_id_ = ++eval_request_id_;
  eval_watcher_.setFuture(QtConcurrent::run(
      [this]() { return engine_session_.EvaluateCpWhite(); }));
}

void MainWindow::OnEvalReady() {
  const quint64 request_id = active_eval_request_id_;
  const int cp = eval_watcher_.result();
  if (request_id != eval_request_id_) {
    // Stale; if eval bar is visible, request latest position.
    if (eval_bar_->isVisible()) {
      RequestEvaluation();
    }
    return;
  }
  eval_bar_->SetEvalCp(cp);
}
