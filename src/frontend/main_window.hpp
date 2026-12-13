#pragma once
#include <QMainWindow>

#include "board_widget.hpp"
#include "game.hpp"
#include "side_panel.hpp"

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget* parent = nullptr);

private:
  Game game_;
  BoardWidget* board_;
  SidePanel* panel_;
};
