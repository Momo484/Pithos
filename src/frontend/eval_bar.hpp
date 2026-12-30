#pragma once

#include <QWidget>

class EvalBar : public QWidget {
  Q_OBJECT
public:
  explicit EvalBar(QWidget* parent = nullptr);

  // centipawns from White's perspective (positive = White better).
  void SetEvalCp(int cp);
  // Shows "off"/hidden state label as empty; bar still paints based on cp.
  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent* event) override;

private:
  int cp_ = 0;  // White perspective
};
