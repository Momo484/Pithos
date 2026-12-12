#pragma once
#include <QLabel>
#include <QWidget>

#include "game.hpp"

class SidePanel : public QWidget {
  Q_OBJECT
public:
  explicit SidePanel(Game& game, QWidget* parent = nullptr);

  // Called after game state change to update the status label.
  void Refresh();

signals:
  void GameStateChanged();

private slots:
  void OnResetClicked();
  void OnUndoClicked();

private:
  Game& game_;
  QLabel* status_label_;
};
