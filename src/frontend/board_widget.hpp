#pragma once
#include <QPixmap>
#include <QWidget>
#include <unordered_map>

#include "game.hpp"
#include "square.hpp"

// QWidget is the base class for anything drawn onto the screen in Qt.
// We inherit from it and override the methods we care about (OOP).
class BoardWidget : public QWidget {
  // Required for any class that uses QT features
  // Must be the very first line inside the class
  // a macro is a preprocessor directive that acts as a simple text replacement
  // tool
  Q_OBJECT

public:
  // Standard Qt widget constructor - always takes an optional parent.
  // Parent owns this widget's memory, so we don't need to delete it.
  // Explicit tells the compiler that the type must be compiled as stated
  explicit BoardWidget(Game& game, QWidget* parent = nullptr);

  QSize sizeHint() const override;
  void SetInteractionEnabled(bool enabled);

public slots:
  // called by main window when side panel triggers a state change
  void Refresh();

signals:
  void GameStateChanged();
  void HumanMoveApplied(const std::string& uci);
  void UndoRequested();
  void ResetRequested();

protected:
  // Qt calls this automatically whenever the widget needs to be redrawn.
  // We use it to draw our chess board
  void paintEvent(QPaintEvent* event) override;

  // Qt calls this when the user clicks the mouse button down.
  void mousePressEvent(QMouseEvent* event) override;

  // When the mouse is moving.
  void mouseMoveEvent(QMouseEvent* event) override;

  // Qt calls this when the user released the mouse button.
  void mouseReleaseEvent(QMouseEvent* event) override;

  // Qt Calls this when the user presses a key
  void keyPressEvent(QKeyEvent* event) override;

private:
  // Helps converts our pixel position on the screen to a board square.

  std::unordered_map<char, QPixmap> piece_pixmaps_;
  Game& game_;
  BackendSquare selected_square_ = {-1, -1};
  bool is_dragging_ = false;
  bool interaction_enabled_ = true;
  QPoint drag_pos_;

  int BackendSquareSize() const;
  BackendSquare PixelToBackendSquare(QPoint p) const;
  bool is_valid_square(BackendSquare square) const;
  void HandleBackendMove(BackendSquare from, BackendSquare to);
  void CancelSelection();
};
