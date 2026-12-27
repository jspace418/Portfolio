#pragma once

#include "../core/gameplay/GameSession.h"

#include <QMainWindow>

#include <memory>

class QLabel;
class QPushButton;

namespace rhythm {

class MainWindow final : public QMainWindow{
    public:
        explicit MainWindow(QWidget* parent = nullptr);

    private:
        static std::unique_ptr<GameSession> createSession();

        void setupUi();
        void refreshUi();

        std::unique_ptr<GameSession> session_;

        QLabel* statusLabel_;
        QLabel* scoreLabel_;
        QLabel* comboLabel_;
        QLabel* progressLabel_;

        QPushButton* startButton_;
        QPushButton* pauseButton_;
        QPushButton* resumeButton_;
        QPushButton* finishButton_;
};

} // namespace rhythm
