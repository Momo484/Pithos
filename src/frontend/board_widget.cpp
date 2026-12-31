#include "board_widget.hpp"

#include <QDebug>       // gives us qDebug() for printing, like cout
#include <QMouseEvent>  // gives us access to mouse click positions
#include <QPainter>     // We use this to draw things
#include <cctype>
#include <string>
#include <unordered_set>

#include "square.hpp"

// --- Constructor

BoardWidget::BoardWidget(Game& game, QWidget* parent)
    : game_(game), QWidget(parent) {
  // Enables mouse tracking so we get mouseMoveEvents without a button holds
  setMouseTracking(true);
  setFocusPolicy(Qt::StrongFocus);
  for (char c : {'P', 'N', 'B', 'R', 'Q', 'K', 'p', 'n', 'b', 'r', 'q', 'k'}) {
    std::string filename = ":/pieces/";
    filename += static_cast<char>(std::tolower(
        static_cast<unsigned char>(c)));  // piece letter — p, n, b, r, q, k
    filename += std::isupper(static_cast<unsigned char>(c))
                    ? 'w'
                    : 'b';  // colour — w for white, b for black
    filename += ".svg";
    piece_pixmaps_[c] = QPixmap(QString::fromStdString(filename));
  }
  for (auto& [ch, px] : piece_pixmaps_) {
    if (px.isNull()) {
      qDebug() << "Failed to load piece:" << ch;
    }
  }
  game.Reset();
}

// --- Helper

int BoardWidget::BackendSquareSize() const {
  // we derive square size from the widget width so it is always correct.
  // width() is a QWidget method that returns the current pixel width.
  return width() / 8;
}

// --- sizeHint

QSize BoardWidget::sizeHint() const { return QSize(800, 800); }

// --- PixeltoBackendSquare

BackendSquare BoardWidget::PixelToBackendSquare(QPoint p) const {
  int sz = BackendSquareSize();
  return {p.x() / sz, p.y() / sz};
}

// --- isValid BackendSquare

bool BoardWidget::is_valid_square(BackendSquare sq) const {
  return sq.x >= 0 && sq.x < 8 && sq.y >= 0 && sq.y < 8;
}

// --- paintEvent
// Called every time the board needs to be redrawn
// call update() to request a redraw, never call ourselves.

void BoardWidget::paintEvent(QPaintEvent*) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setRenderHint(QPainter::SmoothPixmapTransform);
  int sz = BackendSquareSize();

  // precompute hints once — note the rank flip on selectedBackendSquare
  BackendSquare backend_selected = {selected_square_.x, 7 - selected_square_.y};
  std::unordered_set<BackendSquare, BackendSquareHash> move_hints =
      game_.legal_destinations(backend_selected);

  // --- pass 1: draw squares ---
  for (int r = 0; r < 8; ++r) {
    for (int f = 0; f < 8; ++f) {
      BackendSquare sq = {f, r};
      bool is_light = (r + f) % 2 == 0;
      QColor color = is_light ? QColor(240, 217, 181) : QColor(181, 136, 99);
      if (sq == selected_square_) {
        color = QColor(72, 92, 130);
      }
      painter.fillRect(f * sz, r * sz, sz, sz, color);
    }
  }

  // --- pass 2: draw pieces ---
  for (int r = 0; r < 8; ++r) {
    for (int f = 0; f < 8; ++f) {
      BackendSquare sq = {f, r};
      // skip the dragged piece's origin square
      if (is_dragging_ && sq == selected_square_) {
        continue;
      }
      char tile = game_.square(f, 7 - r);
      if (tile != ' ' && piece_pixmaps_.count(tile)) {
        painter.drawPixmap(f * sz, r * sz, sz, sz, piece_pixmaps_.at(tile));
      }
    }
  }

  // --- pass 3: draw move hints on top of everything ---
  painter.setPen(Qt::NoPen);
  for (int r = 0; r < 8; ++r) {
    for (int f = 0; f < 8; ++f) {
      // hints are in backend coordinates, so flip r for lookup
      BackendSquare backend_sq = {f, 7 - r};
      if (!move_hints.count(backend_sq)) {
        continue;
      }

      char tile = game_.square(f, 7 - r);
      if (tile == ' ') {
        // empty square — draw a small centred dot
        painter.setBrush(QColor(0, 0, 0, 80));
        int dot_size = sz / 3;
        int offset = (sz - dot_size) / 2;
        painter.drawEllipse(f * sz + offset, r * sz + offset, dot_size,
                            dot_size);
      } else {
        // occupied square — draw a ring around the edge
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(0, 0, 0, 80), 4));
        int margin = 4;
        painter.drawRect(f * sz + margin, r * sz + margin, sz - margin * 2,
                         sz - margin * 2);
        painter.setPen(Qt::NoPen);
      }
    }
  }

  // --- pass 4: draw ghost piece ---
  if (is_dragging_ && is_valid_square(selected_square_)) {
    char dragged = game_.square(selected_square_.x, 7 - selected_square_.y);
    if (dragged != ' ' && piece_pixmaps_.count(dragged)) {
      painter.drawPixmap(drag_pos_.x() - sz / 2, drag_pos_.y() - sz / 2, sz, sz,
                         piece_pixmaps_.at(dragged));
    }
  }
}

void BoardWidget::SetInteractionEnabled(bool enabled) {
  interaction_enabled_ = enabled;
  if (!interaction_enabled_) {
    CancelSelection();
    update();
  }
}

// --- mousePressEvent
// Called when the user presses the mouse button down

void BoardWidget::mousePressEvent(QMouseEvent* event) {
  if (!interaction_enabled_ || event->button() != Qt::LeftButton) {
    return;
  }
  BackendSquare clicked = PixelToBackendSquare(event->pos());
  if (!is_valid_square(clicked)) {
    return;
  }

  if (selected_square_.x == -1) {
    // nothing selected yet, so we select this square
    selected_square_ = clicked;
    is_dragging_ = false;
    drag_pos_ = event->pos();
  } else {
    // we had something selected
    // so we treat this as a destination click
    if (selected_square_ != clicked) {
      HandleBackendMove(selected_square_, clicked);
    } else {
      CancelSelection();
    }
  }

  // requesting a repaint
  update();
}

// --- mouseMoveEvent
// Called whenever them mouse moves (with button held, since we are not using
// full tracking for drags yet)

void BoardWidget::mouseMoveEvent(QMouseEvent* event) {
  if (!interaction_enabled_ || !(event->buttons() & Qt::LeftButton)) {
    return;
  }
  if (selected_square_.x == -1) {
    return;
  }

  if (!is_dragging_ && (event->pos() - drag_pos_).manhattanLength() > 6) {
    is_dragging_ = true;
  }

  if (is_dragging_) {
    drag_pos_ = event->pos();
    update();
  }
}

// --- mouseReleaseEvent
// Called when the user lets go of the mouse button

void BoardWidget::mouseReleaseEvent(QMouseEvent* event) {
  if (!interaction_enabled_ || event->button() != Qt::LeftButton) {
    return;
  }
  if (selected_square_.x == -1) {
    return;
  }
  BackendSquare released = PixelToBackendSquare(event->pos());
  if (is_dragging_) {
    // drag complete - destination is where they let go.
    if (is_valid_square(released) && !(released == selected_square_)) {
      HandleBackendMove(selected_square_, released);
    } else {
      // dropped on the same square or off board
      CancelSelection();
    }
    is_dragging_ = false;
  }
  // if we were not dragging, we are in click mode
  // the second click is handled in mousePress event not here
  // so we do nothing
  update();
}

// --- Key press event

void BoardWidget::keyPressEvent(QKeyEvent* event) {
  if (event->key() == Qt::Key_R) {
    emit ResetRequested();
  } else if (event->key() == Qt::Key_U) {
    emit UndoRequested();
  }
}

// --- handleBackendMove

void BoardWidget::HandleBackendMove(BackendSquare from, BackendSquare to) {
  std::string uci;
  uci += static_cast<char>('a' + from.x);
  uci += static_cast<char>('1' + (7 - from.y));

  uci += static_cast<char>('a' + to.x);
  uci += static_cast<char>('1' + (7 - to.y));

  qDebug() << "UCI:" << QString::fromStdString(uci);
  const bool applied = game_.SubmitBackendMove(uci);
  if (applied) {
    emit HumanMoveApplied(uci);
  }
  GameResult result = game_.result();
  if (result == GameResult::kDraw) {
    qDebug() << "Drawn Game!" << Qt::endl;
  } else if (result == GameResult::kWhiteWins) {
    qDebug() << "White Wins!" << Qt::endl;
  } else if (result == GameResult::kBlackWins) {
    qDebug() << "Black Wins!" << Qt::endl;
  }
  CancelSelection();
  emit GameStateChanged();
}

// --- CancelSelection()

void BoardWidget::CancelSelection() {
  selected_square_ = {-1, -1};
  is_dragging_ = false;
}

// --- Refresh

void BoardWidget::Refresh() {
  CancelSelection();
  update();
}
