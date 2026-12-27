#include "MainWindow.h"

#include "../core/gameplay/NormalJudgement.h"
#include "../core/gameplay/StandardScoringPolicy.h"
#include "../core/song/Chart.h"
#include "../core/song/TapNote.h"
#include "../core/song/Song.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>

#include <memory>
#include <utility>

namespace rhythm {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), session_(createSession()),
      statusLabel_(nullptr),
      scoreLabel_(nullptr),
      comboLabel_(nullptr),
      progressLabel_(nullptr),
      startButton_(nullptr),
      pauseButton_(nullptr),
      resumeButton_(nullptr),
      finishButton_(nullptr) {

    setupUi();
    refreshUi();
}

std::unique_ptr<GameSession> MainWindow::createSession() {
    // Create a sample chart.
    auto chart = std::make_shared<Chart>();

    chart->addNote(std::make_unique<TapNote>(1000));
    chart->addNote(std::make_unique<TapNote>(2000));
    chart->addNote(std::make_unique<TapNote>(3000));

    // Create a sample song.
    auto song = std::make_shared<Song>("demo-song", "Demo Song", chart);

    // Configure judgement and scoring strategies.
    auto judgement = std::make_shared<NormalJudgement>();
    auto scoring = std::make_shared<StandardScoringPolicy>();

    NoteJudge noteJudge(judgement, scoring);

    return std::make_unique<GameSession>(song, std::move(noteJudge));
}

void MainWindow::setupUi() {
    setWindowTitle("MidFidelity - Game Session");
    resize(500, 350);

    auto* centralWidget = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralWidget);

    auto* titleLabel = new QLabel("Rhythm Game", centralWidget);
    titleLabel->setAlignment(Qt::AlignCenter);

    statusLabel_ = new QLabel(centralWidget);
    statusLabel_->setAlignment(Qt::AlignCenter);

    scoreLabel_ = new QLabel(centralWidget);
    scoreLabel_->setAlignment(Qt::AlignCenter);

    comboLabel_ = new QLabel(centralWidget);
    comboLabel_->setAlignment(Qt::AlignCenter);

    progressLabel_ = new QLabel(centralWidget);
    progressLabel_->setAlignment(Qt::AlignCenter);

    // Create session control buttons.
    startButton_ = new QPushButton("Start", centralWidget);
    pauseButton_ = new QPushButton("Pause", centralWidget);
    resumeButton_ = new QPushButton("Resume", centralWidget);
    finishButton_ = new QPushButton("Finish", centralWidget);

    auto* buttonLayout = new QHBoxLayout();

    buttonLayout->addWidget(startButton_);
    buttonLayout->addWidget(pauseButton_);
    buttonLayout->addWidget(resumeButton_);
    buttonLayout->addWidget(finishButton_);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(statusLabel_);
    mainLayout->addWidget(scoreLabel_);
    mainLayout->addWidget(comboLabel_);
    mainLayout->addWidget(progressLabel_);
    mainLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

    setCentralWidget(centralWidget);

    // Connect UI actions to GameSession transitions.
    connect(startButton_, &QPushButton::clicked, this, [this]() {
        session_->start();
        refreshUi();
    });

    connect(pauseButton_, &QPushButton::clicked, this, [this]() {
        session_->pause();
        refreshUi();
    });

    connect(resumeButton_, &QPushButton::clicked, this, [this]() {
        session_->resume();
        refreshUi();
    });

    connect(finishButton_, &QPushButton::clicked, this, [this]() {
        session_->finish();
        refreshUi();
    });
}

void MainWindow::refreshUi() {
    // Display the current session state.
    switch (session_->status()) {
    case SessionStatus::Preparing:
        statusLabel_->setText("Status: Preparing");
        break;

    case SessionStatus::Playing:
        statusLabel_->setText("Status: Playing");
        break;

    case SessionStatus::Paused:
        statusLabel_->setText("Status: Paused");
        break;

    case SessionStatus::Finished:
        statusLabel_->setText("Status: Finished");
        break;
    }

    // Display current session statistics.
    scoreLabel_->setText("Score: " + QString::number(session_->score().value()));

    comboLabel_->setText("Combo: " + QString::number(session_->combo().value()));

    progressLabel_->setText("Notes judged: " + QString::number(session_->judgedNoteCount()) + " / " + QString::number(session_->song().chart().noteCount()));

    // Enable only the actions valid for the current state.
    const SessionStatus currentStatus = session_->status();

    startButton_->setEnabled(currentStatus == SessionStatus::Preparing);

    pauseButton_->setEnabled(currentStatus == SessionStatus::Playing);

    resumeButton_->setEnabled(currentStatus == SessionStatus::Paused);

    finishButton_->setEnabled(currentStatus == SessionStatus::Playing || currentStatus == SessionStatus::Paused);
}

} // namespace rhythm