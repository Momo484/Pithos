#include "main_window.hpp"

#include <QHBoxLayout>
#include <QWidget>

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
  connect(panel_, &SidePanel::GameStateChanged, panel_, &SidePanel::Refresh);
  connect(board_, &BoardWidget::GameStateChanged, panel_, &SidePanel::Refresh);

  setFixedSize(sizeHint());
}
