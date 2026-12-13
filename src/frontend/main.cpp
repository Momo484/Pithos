#include <QApplication>

#include "main_window.hpp"

int main(int argc, char* argv[]) {
  // QApplication must be created before any widgets
  // It takes argc/argv, because Qt accepts some command line arguments
  QApplication app(argc, argv);

  MainWindow window;
  window.show();

  // app.exec starts the event loop.
  // It blocks here until the window is closed, then returns.
  return app.exec();
}
