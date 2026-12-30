#include "eval_bar.hpp"

#include <QFontMetrics>
#include <QPainter>
#include <algorithm>
#include <cmath>

EvalBar::EvalBar(QWidget* parent) : QWidget(parent) {
  setFixedWidth(44);
}

QSize EvalBar::sizeHint() const { return QSize(44, 800); }

void EvalBar::SetEvalCp(int cp) {
  cp_ = cp;
  update();
}

void EvalBar::paintEvent(QPaintEvent*) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);

  const QRect r = rect();
  // Map eval to white height fraction. Clamp at +/- 1000cp for display.
  const double clamped = std::clamp(static_cast<double>(cp_), -1000.0, 1000.0);
  // Smooth-ish curve so small advantages are visible but it doesn't saturate instantly.
  const double t = 0.5 + 0.5 * std::tanh(clamped / 400.0);  // 0 = all black, 1 = all white
  const int white_height = static_cast<int>(std::round(t * r.height()));
  const int black_height = r.height() - white_height;

  // Black on top, white on bottom (from White's perspective at bottom of board).
  p.fillRect(0, 0, r.width(), black_height, QColor(70, 70, 70));
  p.fillRect(0, black_height, r.width(), white_height, QColor(235, 235, 235));
  p.setPen(QColor(40, 40, 40));
  p.drawRect(r.adjusted(0, 0, -1, -1));

  // Score label. Show from White's perspective as +/-
  const double pawns = cp_ / 100.0;
  QString label;
  if (std::abs(cp_) >= 100000) {
    label = (cp_ > 0) ? "M" : "-M";
  } else {
    label = QString::number(pawns, 'f', 1);
    if (pawns > 0) label = "+" + label;
  }

  QFont font = p.font();
  font.setPointSize(9);
  font.setBold(true);
  p.setFont(font);
  QFontMetrics fm(font);
  const int text_w = fm.horizontalAdvance(label);
  const int text_h = fm.height();

  // Place label near the middle so it's always easy to read.
  const int y_center = r.height() / 2;
  const QRect text_rect((r.width() - text_w) / 2 - 2, y_center - text_h / 2, text_w + 4, text_h);
  // Determine background under the label for contrast.
  const bool center_on_white = y_center >= black_height;
  p.setPen(Qt::NoPen);
  p.setBrush(center_on_white ? QColor(235, 235, 235, 220) : QColor(70, 70, 70, 220));
  p.drawRoundedRect(text_rect.adjusted(-2, -1, 2, 1), 3, 3);
  p.setPen(center_on_white ? QColor(45, 45, 45) : QColor(240, 240, 240));
  p.drawText(text_rect, Qt::AlignCenter, label);
}
