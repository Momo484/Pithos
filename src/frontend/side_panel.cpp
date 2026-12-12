#include "side_panel.hpp"

#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

SidePanel::SidePanel(Game& game, QWidget* parent)
    : game_(game), QWidget(parent) {
  setFixedWidth(180);

  QVBoxLayout* layout = new QVBoxLayout(this);
  layout->setAlignment(Qt::AlignTop);
  layout->setContentsMargins(16, 24, 16, 24);
  layout->setSpacing(10);

  // Title
  QLabel* title = new QLabel("Pithos");
  title->setAlignment(Qt::AlignCenter);
  QFont title_font = title->font();
  title_font.setPointSize(18);
  title_font.setBold(true);
  title->setFont(title_font);

  // Status label
  status_label_ = new QLabel("White to move");
  status_label_->setAlignment(Qt::AlignCenter);
  status_label_->setWordWrap(true);

  // Divider
  QFrame* divider = new QFrame();
  divider->setFrameShape(QFrame::HLine);
  divider->setFrameShadow(QFrame::Sunken);

  // Buttons
  QPushButton* reset_btn = new QPushButton("Reset [R]");
  QPushButton* undo_btn = new QPushButton("Undo [U]");
  QPushButton* play_engine_white = new QPushButton("Play engine as White");
  QPushButton* play_engine_black = new QPushButton("Play engine as Black");
  QPushButton* play_human = new QPushButton("Human vs. Human");

  // Layout
  layout->addWidget(title);
  layout->addSpacing(8);
  layout->addWidget(status_label_);
  layout->addWidget(divider);
  layout->addSpacing(8);
  layout->addWidget(reset_btn);
  layout->addWidget(undo_btn);
  layout->addWidget(divider);
  layout->addWidget(play_human);
  layout->addWidget(play_engine_white);
  layout->addWidget(play_engine_black);
  layout->addStretch();  // pushes everything to the top.

  connect(reset_btn, &QPushButton::clicked, this, &SidePanel::OnResetClicked);
  connect(undo_btn, &QPushButton::clicked, this, &SidePanel::OnUndoClicked);

  // Connect play engine buttons, once engine is made.
}

void SidePanel::OnResetClicked() {
  game_.Reset();
  emit GameStateChanged();
}

void SidePanel::OnUndoClicked() {
  game_.UndoMove();
  emit GameStateChanged();
}

void SidePanel::Refresh() {
  switch (game_.result()) {
    case GameResult::kOngoing:
      status_label_->setText(game_.is_white_turn() ? "White to move"
                                                   : "Black to move");
      break;
    case GameResult::kWhiteWins:
      status_label_->setText("White Wins!");
      break;
    case GameResult::kBlackWins:
      status_label_->setText("Black Wins!");
      break;
    case GameResult::kDraw:
      status_label_->setText("Draw");
      break;
  }
}
