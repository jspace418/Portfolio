#pragma once

#include "../core/song/SongLibrary.h"
#include "../core/gameplay/GameSession.h"
#include "../core/progression/Profile.h"
#include "../core/infrastructure/SaveStore.h"

#include <QMainWindow>
#include <QString>

#include <memory>
#include <string>
#include <vector>
#include <array>

class QLabel;
class QPushButton;
class QAudioOutput;
class QListWidget;
class QMediaPlayer;
class QStackedWidget;
class QTimer;
class QWidget;
class QKeyEvent;

namespace rhythm {

class ChartView;

class MainWindow final : public QMainWindow {
    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override = default;

    protected:
        void keyPressEvent(QKeyEvent* event) override;
        void keyReleaseEvent(QKeyEvent* event) override;

    private:
        void setupUi();

        QWidget* createTitlePage();
        QWidget* createMainPage();
        QWidget* createPlayPage();
        QWidget* createResultsPage();

        void loadSongs();
        void refreshSongList();
        void chooseDifficulty(std::size_t songIndex);

        void startSong(const SongEntry& song, const std::string& difficulty);

        void updatePlayback();
        void showResults();
        void returnToMain();

        void loadKeyBindings();
        void saveKeyBindings() const;
        void showKeySettings();
        int laneForKey(int key) const;

        void refreshJudgedNotes();

        void loadProfile();
        void saveProfile();
        int personalBestScore(const std::string& songId, const std::string& difficulty) const;

        SongLibrary songLibrary_;
        std::vector<SongEntry> songs_;

        Profile profile_{"Player"};
        std::unique_ptr<SaveStore> saveStore_;

        std::shared_ptr<const Chart> currentChart_;
        std::string currentSongId_;
        std::string currentDifficulty_;
        std::unique_ptr<GameSession> gameSession_;

        QStackedWidget* screens_ = nullptr;

        QWidget* titlePage_ = nullptr;
        QWidget* mainPage_ = nullptr;
        QWidget* playPage_ = nullptr;
        QWidget* resultsPage_ = nullptr;

        QListWidget* songList_ = nullptr;

        QLabel* playSongLabel_ = nullptr;
        QLabel* playbackTimeLabel_ = nullptr;
        QLabel* resultScoreLabel_ = nullptr;
        QLabel* resultJudgementLabel_ = nullptr;
        QLabel* gameplayStatsLabel_ = nullptr;
        QLabel* lastJudgementLabel_ = nullptr;

        ChartView* chartView_ = nullptr;

        QMediaPlayer* mediaPlayer_ = nullptr;
        QAudioOutput* audioOutput_ = nullptr;
        QTimer* playbackTimer_ = nullptr;

        std::array<int, 4> laneKeys_{
            Qt::Key_D,
            Qt::Key_F,
            Qt::Key_J,
            Qt::Key_K
        };

        QLabel* laneInputLabel_ = nullptr;
};

} // namespace rhythm