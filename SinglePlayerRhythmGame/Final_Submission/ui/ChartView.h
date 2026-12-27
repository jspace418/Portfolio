#pragma once

#include "../core/song/Chart.h"
#include "../core/gameplay/Judgement.h"

#include <QWidget>
#include <QElapsedTimer>
#include <QTimer>

#include <memory>
#include <vector>
#include <cstddef>

namespace rhythm {

class ChartView final : public QWidget {
    public:
        explicit ChartView(QWidget* parent = nullptr);

        void setChart(std::shared_ptr<const Chart> chart);
        void setCurrentTimeMs(qint64 timeMs);

        // Make a note as judged so it is no longer drawn on screen
        void setNoteJudged(std::size_t index, bool judged = true);

        void setHoldStarted(std::size_t index, bool started);

        void showHitEffect(int lane, Judgement judgement);

        void setScrollSpeed(qreal speed);
        qreal scrollSpeed() const;

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        struct HitEffect {
            int lane;
            Judgement judgement;
            qint64 startTimeMs;
        };

        std::shared_ptr<const Chart> chart_;
        std::vector<bool> judgedNotes_;
        std::vector<bool> startedHolds_;
        std::vector<HitEffect> hitEffects_;

        qint64 currentTimeMs_ = 0;

        QElapsedTimer animationClock_;
        QTimer animationTimer_;

        qreal pixelsPerMs_ = 0.75;
        static constexpr qint64 HitEffectDurationMs = 260;
};

} // namespace rhythm