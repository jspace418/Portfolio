#include "MainWindow.h"
#include "ChartView.h"
#include "../core/gameplay/NormalJudgement.h"
#include "../core/gameplay/StandardScoringPolicy.h"
#include "../core/infrastructure/JsonSaveStore.h"

#include <QApplication>
#include <QString>
#include <QAudioOutput>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMediaPlayer>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QKeyEvent>
#include <QKeySequence>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QSignalBlocker>
#include <QSlider>

#include <filesystem>
#include <memory>
#include <sstream>
#include <utility>
#include <limits>
#include <algorithm>
#include <iterator>

namespace rhythm {
namespace {

int difficultyOrder(const std::string& difficulty)
{
    if(difficulty == "Easy") {
        return 0;
    }

    if(difficulty == "Normal") {
        return 1;
    }

    if(difficulty == "Hard") {
        return 2;
    }

    return 3; // Unknown difficulty
}

QString keyName(int key)
{
    return QKeySequence(key).toString(QKeySequence::NativeText);
}

QString judgementName(Judgement judgement)
{
    switch(judgement) {
        case Judgement::Perfect:
            return "Perfect";

        case Judgement::Great:
            return "Great";

        case Judgement::Good:
            return "Good";

        case Judgement::Miss:
            return "Miss";
    }

    return "Unknown";
}

class KeySettingsDialog final : public QDialog
{
    public:
        explicit KeySettingsDialog(const std::array<int, 4>& currentKeys, QWidget* parent = nullptr) : QDialog(parent), keys_(currentKeys)
        {
            setWindowTitle("Key Settings");
            setModal(true);
            setFocusPolicy(Qt::StrongFocus);

            auto* layout = new QVBoxLayout(this);

            layout->addWidget(new QLabel("Select a lane, then press the key you want to assign to it.", this));

            statusLabel_ = new QLabel("Choose a lane to change its key.", this);

            layout->addWidget(statusLabel_);

            for(int i = 0; i < 4; ++i) {
                auto* button = new QPushButton(this);
                laneButtons_[i] = button;

                updateLaneButton(i);

                layout->addWidget(button);

                connect(button, &QPushButton::clicked, this, [this, i]() {
                    pendingLane_ = i;

                    statusLabel_->setText(QString("Press a key for Lane %1...").arg(i + 1));

                    updateLaneButton(i);
                    setFocus();
                });
            }

            auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);

            layout->addWidget(buttons);

            connect(
                buttons,
                &QDialogButtonBox::accepted,
                this,
                &QDialog::accept
            );

            connect(
                buttons,
                &QDialogButtonBox::rejected,
                this,
                &QDialog::reject
            );
        }

        const std::array<int, 4>& keys() const
        {
            return keys_;
        }

    protected:
        void keyPressEvent(QKeyEvent* event) override
        {
            if(pendingLane_ < 0) {
                QDialog::keyPressEvent(event);
                return;
            }

            if(event->key() == Qt::Key_Escape) {
                pendingLane_ = -1;
                statusLabel_->setText("Key assignment cancelled.");
                return;
            }

            // Ignore modifier-only key presses.
            if(event->key() == Qt::Key_Shift || event->key() == Qt::Key_Control || event->key() == Qt::Key_Alt || event->key() == Qt::Key_Meta) {
                return;
            }

            const int newKey = event->key();

            // A key cannot be assigned to two different lanes.
            for(int i = 0; i < 4; ++i) {
                if (i != pendingLane_ && keys_[i] == newKey) {
                    statusLabel_->setText(QString("%1 is already assigned to Lane %2.").arg(keyName(newKey)).arg(i + 1));
                    return;
                }
            }

            keys_[pendingLane_] = newKey;

            const int changedLane = pendingLane_;
            pendingLane_ = -1;

            updateLaneButton(changedLane);

            statusLabel_->setText(QString("Lane %1 assigned to %2.").arg(changedLane + 1).arg(keyName(newKey)));

            event->accept();
        }

    private:
        void updateLaneButton(int lane)
        {
            laneButtons_[lane]->setText(QString("Lane %1: %2").arg(lane + 1).arg(keyName(keys_[lane])));

            if(pendingLane_ == lane) {
                laneButtons_[lane]->setStyleSheet("font-weight: bold; border: 2px solid #3498db;");
            }
            else {
                laneButtons_[lane]->setStyleSheet("");
            }
        }

        std::array<int, 4> keys_;
        std::array<QPushButton*, 4> laneButtons_{};

        QLabel* statusLabel_ = nullptr;
        int pendingLane_ = -1;
};

} // namespace


MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), songLibrary_(std::filesystem::current_path() / "songs")
{
    saveStore_ = std::make_unique<JsonSaveStore>(QString::fromStdString((std::filesystem::current_path() / "saves").string()));
    loadProfile();

    setupUi();
    loadKeyBindings();

    QSettings settings("Rhythm Game", "RhythmGame");
    chartView_->setScrollSpeed(settings.value("gameplay/scrollSpeed", 0.75).toDouble());

    loadSongs();

    setWindowTitle("Rhythm Game");
    resize(900, 700);
    screens_->setCurrentWidget(titlePage_);

    setFocusPolicy(Qt::StrongFocus);
}

void MainWindow::setupUi()
{
    screens_ = new QStackedWidget(this);

    titlePage_ = createTitlePage();
    mainPage_ = createMainPage();
    playPage_ = createPlayPage();
    resultsPage_ = createResultsPage();

    screens_->addWidget(titlePage_);
    screens_->addWidget(mainPage_);
    screens_->addWidget(playPage_);
    screens_->addWidget(resultsPage_);

    setCentralWidget(screens_);

    // Audio objects are owned by the main window.
    audioOutput_ = new QAudioOutput(this);
    mediaPlayer_ = new QMediaPlayer(this);
    mediaPlayer_->setAudioOutput(audioOutput_);
    audioOutput_->setVolume(0.5);

    connect(
        mediaPlayer_,
        &QMediaPlayer::mediaStatusChanged,
        this,
        [this](QMediaPlayer::MediaStatus status) {
            if (status == QMediaPlayer::EndOfMedia) {
                showResults();
            }
        }
    );

    playbackTimer_ = new QTimer(this);
    playbackTimer_->setInterval(16);

    connect(
        playbackTimer_,
        &QTimer::timeout,
        this,
        [this]() {
            updatePlayback();
        }
    );

    connect(
        mediaPlayer_,
        &QMediaPlayer::errorOccurred,
        this,
        [this](QMediaPlayer::Error, const QString& message) {
            QMessageBox::critical(this, "Audio Playback Error", message);
            mediaPlayer_->stop();
            playbackTimer_->stop();
        }
    );
}

QWidget* MainWindow::createTitlePage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel("RHYTHM GAME", page);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 36px; font-weight: bold;");

    auto* playButton = new QPushButton("Play", page);
    auto* creditsButton = new QPushButton("Credits", page);
    auto* exitButton = new QPushButton("End Game", page);

    layout->addStretch();
    layout->addWidget(title);
    layout->addSpacing(30);
    layout->addWidget(playButton);
    layout->addWidget(creditsButton);
    layout->addWidget(exitButton);
    layout->addStretch();

    layout->setAlignment(Qt::AlignHCenter);
    layout->setContentsMargins(180, 30, 180, 30);

    connect(playButton, &QPushButton::clicked, this, [this]() {
        refreshSongList();
        screens_->setCurrentWidget(mainPage_);
    });

    connect(
        creditsButton,
        &QPushButton::clicked,
        this,
        [this]() {
            QMessageBox::about(
                this,
                "Credits",
                "Rhythm Game by Seongmin Park\n"
                "CS3307 course project.\n\n"
                "Special Thanks to:\nLime and Reku Mochizuki"
            );
        }
    );

    connect(
        exitButton,
        &QPushButton::clicked,
        this,
        []() {
            QApplication::quit();
        }
    );

    return page;
}

QWidget* MainWindow::createMainPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel("Select a Song", page);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 26px; font-weight: bold;");

    songList_ = new QListWidget(page);
    songList_->setSpacing(5);

    auto* backButton = new QPushButton("Back to Title", page);
    auto* scrollSpeedButton = new QPushButton("Scroll Speed", page);
    auto* keySettingsButton = new QPushButton("Key Settings", page);

    layout->addWidget(title);
    layout->addWidget(songList_);
    layout->addWidget(scrollSpeedButton);
    layout->addWidget(keySettingsButton);
    layout->addWidget(backButton);

    connect(
        songList_,
        &QListWidget::itemClicked,
        this,
        [this](QListWidgetItem* item) {
            const auto index =
                item->data(Qt::UserRole).toULongLong();

            if (index < songs_.size()) {
                chooseDifficulty(static_cast<std::size_t>(index));
            }
        }
    );

    connect(backButton, &QPushButton::clicked, this, [this]() {
        screens_->setCurrentWidget(titlePage_);
    });

    connect(keySettingsButton, &QPushButton::clicked, this, [this]() {
        showKeySettings();
    });

    connect(scrollSpeedButton, &QPushButton::clicked, this, [this]() {
        QDialog dialog(this);
        dialog.setWindowTitle("Scroll Speed Settings");
        dialog.setModal(true);
        dialog.resize(350, 150);

        auto* layout = new QVBoxLayout(&dialog);

        const qreal previousSpeed = chartView_->scrollSpeed();

        auto* speedLabel = new QLabel(QString("Scroll Speed: %1x").arg(previousSpeed, 0, 'f', 2), &dialog);

        auto* slider = new QSlider(Qt::Horizontal, &dialog);
        slider->setRange(25, 150);
        slider->setValue(static_cast<int>(previousSpeed * 100));
        slider->setTickInterval(25);
        slider->setTickPosition(QSlider::TicksBelow);

        layout->addWidget(speedLabel);
        layout->addWidget(slider);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);

        layout->addWidget(buttons);

        // Update the speed immediately while moving the slider.
        connect(slider, &QSlider::valueChanged, this, [this, speedLabel](int value) {
            const qreal speed = value / 100.0;

            chartView_->setScrollSpeed(speed);

            speedLabel->setText(QString("Scroll Speed: %1x").arg(speed, 0, 'f', 2));
        });

        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);

        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if(dialog.exec() == QDialog::Accepted) {
            QSettings settings("Rhythm Game", "RhythmGame");

            settings.setValue("gameplay/scrollSpeed", chartView_->scrollSpeed());

            settings.sync();
        }
        else {
            // Restore the previous speed if cancelled.
            chartView_->setScrollSpeed(previousSpeed);
        }
    });

    return page;
}

QWidget* MainWindow::createPlayPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    playSongLabel_ = new QLabel(page);
    playSongLabel_->setAlignment(Qt::AlignCenter);
    playSongLabel_->setStyleSheet("font-size: 20px; font-weight: bold;");

    playbackTimeLabel_ = new QLabel("00:00", page);
    playbackTimeLabel_->setAlignment(Qt::AlignCenter);

    gameplayStatsLabel_ = new QLabel("Score: 0    Combo: 0", page);
    gameplayStatsLabel_->setAlignment(Qt::AlignCenter);

    lastJudgementLabel_ = new QLabel("Waiting for Input...", page);
    lastJudgementLabel_->setAlignment(Qt::AlignCenter);

    laneInputLabel_ = new QLabel("Controls: D   F   J   K", page);

    laneInputLabel_->setAlignment(Qt::AlignCenter);

    chartView_ = new ChartView(page);

    auto* quitButton = new QPushButton("Quit to Song Selection (esc)", page);

    layout->addWidget(playSongLabel_);
    layout->addWidget(playbackTimeLabel_);
    layout->addWidget(gameplayStatsLabel_);
    layout->addWidget(lastJudgementLabel_);
    layout->addWidget(chartView_, 1);
    layout->addWidget(laneInputLabel_);
    layout->addWidget(quitButton);

    connect(quitButton, &QPushButton::clicked, this, [this]() {
        mediaPlayer_->stop();
        playbackTimer_->stop();
        returnToMain();
    });

    return page;
}

QWidget* MainWindow::createResultsPage()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel("Song Results", page);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 28px; font-weight: bold;");

    resultScoreLabel_ = new QLabel(page);
    resultScoreLabel_->setAlignment(Qt::AlignCenter);

    resultJudgementLabel_ = new QLabel(page);
    resultJudgementLabel_->setAlignment(Qt::AlignCenter);

    auto* nextButton = new QPushButton("Next", page);

    layout->addStretch();
    layout->addWidget(title);
    layout->addWidget(resultScoreLabel_);
    layout->addWidget(resultJudgementLabel_);
    layout->addSpacing(20);
    layout->addWidget(nextButton);
    layout->addStretch();

    connect(nextButton, &QPushButton::clicked, this, [this]() {
        returnToMain();
    });

    return page;
}

void MainWindow::loadSongs()
{
    std::vector<std::string> warnings;

    try {
        songs_ = songLibrary_.discover(&warnings);
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Song Loading Error", QString::fromStdString(error.what()));
    }

    refreshSongList();

    if (!warnings.empty()) {
        QString message;

        for (const auto& warning : warnings) {
            message += QString::fromStdString(warning) + "\n";
        }

        QMessageBox::warning(this, "Some Songs Could Not Be Loaded", message);
    }
}

void MainWindow::refreshSongList()
{
    songList_->clear();

    for(std::size_t i = 0; i < songs_.size(); ++i) {
        const auto& song = songs_[i];

        QString text = QString::fromStdString(song.title) + "\nComposer: " + QString::fromStdString(song.composer);

        text += "\n";

        std::vector<std::pair<std::string, std::filesystem::path>> orderedCharts(song.charts.begin(), song.charts.end());

        std::stable_sort(orderedCharts.begin(), orderedCharts.end(),
            [](const auto& a, const auto& b) {
                return difficultyOrder(a.first) < difficultyOrder(b.first);
            }
        );

        for(const auto& [difficulty, path] : orderedCharts) {
            Q_UNUSED(path);

            const int best = personalBestScore(song.id, difficulty);

            text += QString::fromStdString(difficulty);
            text += "  |  Best: ";

            if(best >= 0) {
                text += QString::number(best);
            }
            else {
                text += "-";
            }

            text += "\n";
        }

        auto* item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, static_cast<qulonglong>(i));

        songList_->addItem(item);
    }

    if(songs_.empty()) {
        songList_->addItem("No songs found. Check the songs/ directory.");
    }
}

void MainWindow::chooseDifficulty(std::size_t songIndex)
{
    if(songIndex >= songs_.size()) {
        return;
    }

    const SongEntry& song = songs_[songIndex];

    QDialog dialog(this);
    dialog.setWindowTitle(QString("Choose Difficulty — %1").arg(QString::fromStdString(song.title)));

    auto* layout = new QVBoxLayout(&dialog);

    layout->addWidget(new QLabel(QString("Choose a difficulty for %1").arg(QString::fromStdString(song.title)), &dialog));

    std::string selectedDifficulty;

    std::vector<std::pair<std::string, std::filesystem::path>> orderedCharts(song.charts.begin(), song.charts.end());

    std::stable_sort(orderedCharts.begin(), orderedCharts.end(),
        [](const auto& a, const auto& b) {
            return difficultyOrder(a.first) < difficultyOrder(b.first);
        }
    );

    for(const auto& [difficulty, path] : orderedCharts) {
        Q_UNUSED(path);

        QString buttonText = QString::fromStdString(difficulty);
        const int best = personalBestScore(song.id, difficulty);

        if(best >= 0) {
            buttonText += " - Best: ";
            buttonText += QString::number(best);
        }

        auto* button = new QPushButton(buttonText, &dialog);
        layout->addWidget(button);

        connect(
            button,
            &QPushButton::clicked,
            &dialog,
            [&dialog, &selectedDifficulty, difficulty]() {
                selectedDifficulty = difficulty;
                dialog.accept();
            }
        );
    }

    auto* cancelButton = new QPushButton("Cancel", &dialog);
    layout->addWidget(cancelButton);

    connect(
        cancelButton,
        &QPushButton::clicked,
        &dialog,
        &QDialog::reject
    );

    if(dialog.exec() == QDialog::Accepted &&
        !selectedDifficulty.empty()) {
        startSong(song, selectedDifficulty);
    }
}

void MainWindow::startSong(const SongEntry& song, const std::string& difficulty)
{
    try {
        currentChart_ = songLibrary_.loadChart(song, difficulty);
        currentSongId_ = song.id;
        currentDifficulty_ = difficulty;

        // Create domain Song object
        auto sessionSong = std::make_shared<Song>(song.id, song.title, currentChart_);

        // Configure the judgement and scoring policies
        std::shared_ptr<const NoteJudgement> judgement = std::make_shared<NormalJudgement>();
        std::shared_ptr<const ScoringPolicy> scoring = std::make_shared<StandardScoringPolicy>();

        NoteJudge noteJudge(std::move(judgement), std::move(scoring));

        // Create and Start the gameplay session
        gameSession_ = std::make_unique<GameSession>(std::move(sessionSong), std::move(noteJudge));

        if(!gameSession_->start()) {
            throw std::runtime_error("Could not start the gameplay session");
        }
        
        chartView_->setChart(currentChart_);

        playSongLabel_->setText(QString("%1 — %2").arg(QString::fromStdString(song.title)).arg(QString::fromStdString(difficulty)));

        playbackTimeLabel_->setText("00:00");
        gameplayStatsLabel_->setText("Score: 0    Combo: 0");
        lastJudgementLabel_->setText("Waiting for Input...");

        laneInputLabel_->setText(QString("Controls: %1 %2 %3 %4").arg(keyName(laneKeys_[0])).arg(keyName(laneKeys_[1])).arg(keyName(laneKeys_[2])).arg(keyName(laneKeys_[3])));

        mediaPlayer_->stop();

        mediaPlayer_->setSource(QUrl::fromLocalFile(QString::fromStdString(song.audioPath.string())));

        screens_->setCurrentWidget(playPage_);
        setFocus();

        playbackTimer_->start();
        mediaPlayer_->play();
    }
    catch (const std::exception& error) {
        gameSession_.reset();

        QMessageBox::critical(this, "Could Not Load Song", QString::fromStdString(error.what()));
    }
}

void MainWindow::updatePlayback()
{
    if (!currentChart_) {
        return;
    }

    const qint64 position = mediaPlayer_->position();

    chartView_->setCurrentTimeMs(position);

    const qint64 seconds = position / 1000;
    const qint64 minutes = seconds / 60;
    const qint64 remainingSeconds = seconds % 60;

    playbackTimeLabel_->setText(QString("%1:%2").arg(minutes, 2, 10, QChar('0')).arg(remainingSeconds, 2, 10, QChar('0')));

    if(position >= 0 && position <= std::numeric_limits<int>::max()) {
        gameSession_->update(static_cast<int>(position));
        refreshJudgedNotes();
    }

    gameplayStatsLabel_->setText(QString("Score: %1    Combo: %2").arg(gameSession_->score().value()).arg(gameSession_->combo().value()));

    if(gameSession_->status() == SessionStatus::Finished) {
        showResults();
    }
}

void MainWindow::showResults()
{
    const int perfect = static_cast<int>(gameSession_->judgementCount(Judgement::Perfect));
    const int great = static_cast<int>(gameSession_->judgementCount(Judgement::Great));
    const int good = static_cast<int>(gameSession_->judgementCount(Judgement::Good));
    const int miss = static_cast<int>(gameSession_->judgementCount(Judgement::Miss));

    const int total = perfect + great + good + miss;
    double accuracy = 0.0;

    if(total > 0) {
        accuracy = (perfect * 100.0 + great * 75.0 + good * 50.0) / total;
    }

    const int score = gameSession_->score().value();
    const int maxCombo = gameSession_->combo().maxValue();

    profile_.addResult(SongResult(currentSongId_, currentDifficulty_, score, maxCombo, accuracy));

    saveProfile();

    resultScoreLabel_->setText(QString("Final Score: %1\nMax Combo: %2\nAccuracy: %3%").arg(score).arg(maxCombo).arg(accuracy, 0, 'f', 2));
    resultJudgementLabel_->setText(QString("Perfect: %1\nGreat: %2\nGood: %3\nMiss: %4").arg(perfect).arg(great).arg(good).arg(miss));

    refreshSongList();

    screens_->setCurrentWidget(resultsPage_);
}

void MainWindow::returnToMain()
{
    mediaPlayer_->stop();
    playbackTimer_->stop();

    currentChart_.reset();
    currentSongId_.clear();
    currentDifficulty_.clear();

    gameSession_.reset();

    refreshSongList();
    screens_->setCurrentWidget(mainPage_);
}

void MainWindow::loadKeyBindings()
{
    QSettings settings("Rhythm Game", "RhythmGame");

    const std::array<int, 4> defaults {
        Qt::Key_D,
        Qt::Key_F,
        Qt::Key_J,
        Qt::Key_K
    };

    std::array<int, 4> loadedKeys {};

    for(int i = 0; i < 4; ++i) {
        const QString settingName = QString("controls/lane%1").arg(i + 1);

        loadedKeys[i] = settings.value(settingName, defaults[i]).toInt();

        if(loadedKeys[i] == 0) {
            loadedKeys[i] = defaults[i];
        }
    }

    // Reject invalid key assignment
    bool invalidKeys = false;

    for(int i = 0; i < 4; ++i) {
        for(int j = 0; j < 4; ++j) {
            if(loadedKeys[i] == loadedKeys[j]) {
                invalidKeys = true;
                break;
            }
        }

        if(invalidKeys) {
            break;
        }
    }

    if(invalidKeys) {
        loadedKeys = defaults;
    }
}

void MainWindow::saveKeyBindings() const
{
    QSettings settings("Rhythm Game", "RhythmGame");

    for(int i = 0; i < 4; ++i) {
        settings.setValue(QString("controls/lane%1").arg(i + 1), laneKeys_[i]);
    }

    settings.sync();
}

void MainWindow::showKeySettings()
{
    KeySettingsDialog dialog(laneKeys_, this);

    if(dialog.exec() == QDialog::Accepted) {
        laneKeys_ = dialog.keys();
        saveKeyBindings();

        QMessageBox::information(this, "Key Settings", "Your key assignments have been saved.");
    }
}

int MainWindow::laneForKey(int key) const
{
    for(int i = 0; i < 4; ++i) {
        if(laneKeys_[i] == key) {
            return i;
        }
    }

    return -1;
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if(screens_->currentWidget() == playPage_ && event->key() == Qt::Key_Escape) {
        if(mediaPlayer_) {
            mediaPlayer_->stop();
        }

        if(gameSession_ && gameSession_->status() != SessionStatus::Finished) {
            gameSession_->finish();
        }

        playbackTimer_->stop();

        gameSession_.reset();

        screens_->setCurrentWidget(mainPage_);

        event->accept();
        return;
    }

    if(screens_->currentWidget() != playPage_ || !gameSession_ || gameSession_->status() != SessionStatus::Playing) {
        QMainWindow::keyPressEvent(event);
        return;
    }

    if(event->isAutoRepeat()) {
        event->accept();
        return;
    }

    const int lane = laneForKey(event->key());

    if(lane < 0) {
        QMainWindow::keyPressEvent(event);
        return;
    }

    const int timestampMs = static_cast<int>(mediaPlayer_->position());

    PlayerInput input(timestampMs, lane, InputAction::Press);

    const auto result = gameSession_->submitInput(input);
    refreshJudgedNotes();

    if(result) {
        lastJudgementLabel_->setText(judgementName(*result));

        if(*result != Judgement::Miss) {
            chartView_->showHitEffect(lane, *result);
        }
    }
    else {
        lastJudgementLabel_->setText(QString("Lane %1 pressed").arg(lane + 1));
    }

    if(result) {
        lastJudgementLabel_->setText(judgementName(*result));
    }
    else {
        lastJudgementLabel_->setText(QString("Lane %1 pressed").arg(lane + 1));
    }

    gameplayStatsLabel_->setText(QString("Score: %1    Combo: %2").arg(gameSession_->score().value()).arg(gameSession_->combo().value()));

    event->accept();
}

void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if(screens_->currentWidget() != playPage_ || !gameSession_ || gameSession_->status() != SessionStatus::Playing) {
        QMainWindow::keyReleaseEvent(event);
        return;
    }

    if(event->isAutoRepeat()) {
        event->accept();
        return;
    }

    const int lane = laneForKey(event->key());

    if(lane < 0) {
        QMainWindow::keyReleaseEvent(event);
        return;
    }

    const int timestampMs = static_cast<int>(mediaPlayer_->position());

    PlayerInput input(timestampMs, lane, InputAction::Release);

    const auto result = gameSession_->submitInput(input);
    refreshJudgedNotes();

    if(result) {
        lastJudgementLabel_->setText(judgementName(*result));

        if(*result != Judgement::Miss) {
            chartView_->showHitEffect(lane, *result);
        }
    }

    gameplayStatsLabel_->setText(
        QString("Score: %1    Combo: %2")
            .arg(gameSession_->score().value())
            .arg(gameSession_->combo().value())
    );

    event->accept();

    if (result) {
        lastJudgementLabel_->setText(judgementName(*result));
    }

    gameplayStatsLabel_->setText(QString("Score: %1    Combo: %2").arg(gameSession_->score().value()).arg(gameSession_->combo().value()));

    event->accept();
}

void MainWindow::refreshJudgedNotes()
{
    if(!gameSession_ || !chartView_) {
        return;
    }

    for(std::size_t i = 0; i < currentChart_->noteCount(); ++i) {
        chartView_->setNoteJudged(i, gameSession_->isNoteJudged(i));
        chartView_->setHoldStarted(i, gameSession_->isHoldStarted(i));
    }
}

void MainWindow::loadProfile()
{
    try {
        const auto loaded = saveStore_->load(profile_.playerName());

        if(loaded) {
            profile_ = *loaded;
        }
    }
    catch(const std::exception& error) {
        QMessageBox::warning(this, "Save Loading Error", QString("Could not load your saved profile.\nA new profile will be used for this session.\n\n%1").arg(error.what()));
    }
}

void MainWindow::saveProfile()
{
    try {
        saveStore_->save(profile_);
    }
    catch(const std::exception& error) {
        QMessageBox::warning(this, "Save Error", QString("Could not save your profile:\n%1").arg(error.what()));
    }
}

int MainWindow::personalBestScore(const std::string& songId, const std::string& difficulty) const
{
    const SongResult* result = profile_.bestResult(songId, difficulty);

    return result ? result->score() : -1;
}

} // namespace rhythm