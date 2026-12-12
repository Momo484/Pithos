#pragma once
#include <QMainWindow>

#include "BoardWidget.hpp"
#include "Game.hpp"
#include "SidePanel.hpp"

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget* parent = nullptr);

private:
  Game game_;
  BoardWidget* board_;
  SidePanel* panel_;
};
