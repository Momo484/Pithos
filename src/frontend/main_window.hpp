#pragma once
#include <QFutureWatcher>
#include <QMainWindow>
#include <optional>
#include <string>

#include "board_widget.hpp"
#include "engine_adapter.hpp"
#include "eval_bar.hpp"
#include "game.hpp"
#include "side_panel.hpp"

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget* parent = nullptr);

private slots:
  void MaybePlayEngineBackendMove();
  void SetEngineMode(SidePanel::EngineMode mode);
  void HandleResetRequested();
  void HandleUndoRequested();
  void OnEngineMoveReady();
  void OnEvalReady();
  void SetEvalBarVisible(bool visible);
  void OnHumanMoveApplied(const std::string& uci);

private:
  bool IsEngineTurn() const;
  void RefreshUi();
  void RequestEvaluation();

  Game game_;
  HerodotusSession engine_session_;
  BoardWidget* board_;
  SidePanel* panel_;
  EvalBar* eval_bar_;
  SidePanel::EngineMode engine_mode_ = SidePanel::EngineMode::kHumanVsHuman;
  bool engine_thinking_ = false;
  quint64 engine_request_id_ = 0;
  quint64 active_engine_request_id_ = 0;
  quint64 eval_request_id_ = 0;
  quint64 active_eval_request_id_ = 0;
  QFutureWatcher<std::optional<std::string>> engine_watcher_;
  QFutureWatcher<int> eval_watcher_;
};
