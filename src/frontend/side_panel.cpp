#include "side_panel.hpp"

#include <QCheckBox>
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
  QPushButton* play_engine_vs_engine = new QPushButton("Engine vs engine");
  QPushButton* play_human = new QPushButton("Human vs. Human");
  QCheckBox* eval_bar_toggle = new QCheckBox("Show evaluation bar");
  eval_bar_toggle->setChecked(false);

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
  layout->addWidget(play_engine_vs_engine);
  layout->addWidget(divider);
  layout->addWidget(eval_bar_toggle);
  layout->addStretch();  // pushes everything to the top.

  connect(reset_btn, &QPushButton::clicked, this, &SidePanel::OnResetClicked);
  connect(undo_btn, &QPushButton::clicked, this, &SidePanel::OnUndoClicked);
  connect(play_human, &QPushButton::clicked, this,
          [this]() { emit EngineModeChanged(EngineMode::kHumanVsHuman); });
  connect(play_engine_white, &QPushButton::clicked, this, [this]() {
    emit EngineModeChanged(EngineMode::kPlayAsWhite);
  });
  connect(play_engine_black, &QPushButton::clicked, this, [this]() {
    emit EngineModeChanged(EngineMode::kPlayAsBlack);
  });
  connect(play_engine_vs_engine, &QPushButton::clicked, this, [this]() {
    emit EngineModeChanged(EngineMode::kEngineVsEngine);
  });
  connect(eval_bar_toggle, &QCheckBox::toggled, this,
          [this](bool checked) { emit EvalBarToggled(checked); });
}

void SidePanel::OnResetClicked() {
  emit ResetRequested();
}

void SidePanel::OnUndoClicked() {
  emit UndoRequested();
}

void SidePanel::Refresh() { Refresh(false, false, false); }

void SidePanel::Refresh(bool vs_engine, bool engine_thinking, bool engine_turn) {
  QString status;
  switch (game_.result()) {
    case GameResult::kOngoing:
      status = game_.is_white_turn() ? "White to move" : "Black to move";
      break;
    case GameResult::kWhiteWins:
      status = "White Wins!";
      break;
    case GameResult::kBlackWins:
      status = "Black Wins!";
      break;
    case GameResult::kDraw:
      status = "Draw";
      break;
  }

  if (vs_engine && game_.result() == GameResult::kOngoing) {
    if (engine_thinking) {
      status += "\n\nvs Herodotus\nEngine: thinking...";
    } else if (engine_turn) {
      status += "\n\nvs Herodotus\nEngine to move";
    } else {
      status += "\n\nvs Herodotus\nYour turn";
    }
  } else if (vs_engine) {
    status += "\n\nvs Herodotus";
  }
  status_label_->setText(status);
}
