#pragma once
#include <QLabel>
#include <QWidget>

#include "game.hpp"

class SidePanel : public QWidget {
  Q_OBJECT
public:
  enum class EngineMode { kHumanVsHuman, kPlayAsWhite, kPlayAsBlack, kEngineVsEngine };

  explicit SidePanel(Game& game, QWidget* parent = nullptr);

  // Called after game state change to update the status label.
  void Refresh();
  void Refresh(bool vs_engine, bool engine_thinking, bool engine_turn = false);

signals:
  void GameStateChanged();
  void EngineModeChanged(EngineMode mode);
  void UndoRequested();
  void ResetRequested();
  void EvalBarToggled(bool enabled);

private slots:
  void OnResetClicked();
  void OnUndoClicked();

private:
  Game& game_;
  QLabel* status_label_;
};
