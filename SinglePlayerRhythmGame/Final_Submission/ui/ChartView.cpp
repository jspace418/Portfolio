#include "ChartView.h"

#include "../core/song/HoldNote.h"

#include <QPainter>
#include <QPaintEvent>
#include <QPen>

#include <algorithm>
#include <cstdint>
#include <utility>

namespace rhythm {

ChartView::ChartView(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(400, 450);
    setAutoFillBackground(true);

    animationClock_.start();
    animationTimer_.setInterval(16);

    
    connect(&animationTimer_, &QTimer::timeout, this, [this]() {
        const qint64 now = animationClock_.elapsed();

        hitEffects_.erase(
            std::remove_if(hitEffects_.begin(), hitEffects_.end(), [now](const HitEffect& effect) {
                return now - effect.startTimeMs >= HitEffectDurationMs;
            }), 
            hitEffects_.end()
        );

        update();

        if(hitEffects_.empty()) {
            animationTimer_.stop();
        }
    });

}


void ChartView::setChart(std::shared_ptr<const Chart> chart)
{
    chart_ = std::move(chart);
    currentTimeMs_ = 0;

    judgedNotes_.assign(chart_ ? chart_->noteCount() : 0, false);
    startedHolds_.assign(chart_ ? chart_->noteCount() : 0, false);

    hitEffects_.clear();
    animationTimer_.stop();

    update();
}


void ChartView::setCurrentTimeMs(qint64 timeMs)
{
    currentTimeMs_ = std::max<qint64>(0, timeMs);
    update();
}

void ChartView::setNoteJudged(std::size_t index, bool judged)
{
    if(index >= judgedNotes_.size()) {
        return;
    }

    judgedNotes_[index] = judged;
    update();
}

void ChartView::setHoldStarted(std::size_t index, bool started)
{
    if(index >= startedHolds_.size()) {
        startedHolds_.resize(index + 1, false);
    }

    startedHolds_[index] = started;
    update();
}


void ChartView::showHitEffect(int lane, Judgement judgement)
{
    if(lane < 0 || lane >= 4 || judgement == Judgement::Miss) {
        return;
    }

    hitEffects_.push_back({
        lane, judgement, animationClock_.elapsed()
    });

    if(!animationTimer_.isActive()) {
        animationTimer_.start();
    }

    update();
}

void ChartView::setScrollSpeed(qreal speed)
{
    pixelsPerMs_ = std::clamp(speed, 0.25, 1.50);
    update();
}

qreal ChartView::scrollSpeed() const
{
    return pixelsPerMs_;
}

void ChartView::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(rect(), QColor(20, 22, 32));

    const qreal laneWidth = width() / 4.0;
    const qreal hitLineY = height() - 75.0;

    // Draw lane backgrounds and separators.
    for(int lane = 0; lane < 4; ++lane) {
        const QRectF laneRect(lane * laneWidth, 0, laneWidth, height());

        painter.fillRect(laneRect, lane % 2 == 0 ? QColor(29, 32, 45) : QColor(36, 39, 53));

        painter.setPen(QPen(QColor(75, 80, 100), 1));
        painter.drawLine(QPointF((lane + 1) * laneWidth, 0), QPointF((lane + 1) * laneWidth, height()));

        painter.setPen(Qt::white);
        painter.drawText(QRectF(lane * laneWidth, height() - 45, laneWidth, 30), Qt::AlignCenter, QString::number(lane + 1));
    }

    // Draw the judgement line.
    painter.setPen(QPen(QColor(255, 220, 100), 3));
    painter.drawLine(QPointF(0, hitLineY), QPointF(width(), hitLineY));

    // Draw animated hit effects.
    const qint64 now = animationClock_.elapsed();

    for(const auto& effect : hitEffects_) {
        const qint64 age = now - effect.startTimeMs;

        if(age < 0 || age >= HitEffectDurationMs) {
            continue;
        }

        const qreal progress = static_cast<qreal>(age) / HitEffectDurationMs;

        const qreal centerX = (effect.lane + 0.5) * laneWidth;

        const qreal radius = 12.0 + progress * 38.0;
        const int alpha = static_cast<int>(255 * (1.0 - progress));

        // Select colour based on judgement.
        QColor effectColor;

        switch(effect.judgement) {
            case Judgement::Perfect:
                effectColor = QColor(0, 220, 255); // Cyan
                break;

            case Judgement::Great:
                effectColor = QColor(255, 105, 180); // Pink
                break;

            case Judgement::Good:
                effectColor = QColor(144, 238, 144); // Light green
                break;

            case Judgement::Miss:
                continue;
        }

        // Expanding ring.
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(
            QColor(effectColor.red(), effectColor.green(), effectColor.blue(), alpha), 4.0 - progress * 2.0
        ));

        painter.drawEllipse(QPointF(centerX, hitLineY), radius, radius);

        // Brief lane flash.
        effectColor.setAlpha(static_cast<int>(75 * (1.0 - progress)));

        painter.fillRect(QRectF(effect.lane * laneWidth, hitLineY - 24.0, laneWidth, 48.0), effectColor);
    }

    if(!chart_) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "No chart loaded");

        return;
    }

    const qint64 offsetMs = chart_->offsetMs();

    for(std::size_t i = 0; i < chart_->notes().size(); ++i) {
        const auto& note = chart_->notes()[i];

        const bool judged = i < judgedNotes_.size() && judgedNotes_[i];

        const bool holdStarted = i < startedHolds_.size() && startedHolds_[i];

        if(judged || !note) {
            continue;
        }

        const int lane = note->lane();

        if(lane < 0 || lane >= 4) {
            continue;
        }

        const qint64 noteTime = static_cast<qint64>(note->timestampMs()) + offsetMs;

        const qreal headY = hitLineY - (noteTime - currentTimeMs_) * pixelsPerMs_;

        const qreal x = lane * laneWidth + 9.0;
        const qreal noteWidth = laneWidth - 18.0;

        // Don't draw notes far outside the visible area.
        if(headY < -150 || headY > height() + 100) {
            continue;
        }

        if(note->type() == NoteType::Hold) {
            const auto* hold = dynamic_cast<const HoldNote*>(note.get());

            if(!hold) {
                continue;
            }

            const qint64 endTime = noteTime + hold->durationMs();

            const qreal tailY = hitLineY - static_cast<qreal>(endTime - currentTimeMs_) * pixelsPerMs_;

            qreal top;
            qreal bottom;

            if(holdStarted) {
                // Keep the hold body visible until its tail reaches the line.
                top = tailY;
                bottom = hitLineY;
            }
            else {
                top = std::min(headY, tailY);
                bottom = std::max(headY, tailY);
            }

            painter.setPen(QPen(QColor(100, 190, 255), 2));
            painter.setBrush(QColor(65, 135, 220, 190));

            if(bottom > top) {
                painter.drawRoundedRect(QRectF(x, top, noteWidth, bottom - top), 6, 6);
            }

            // Draw the hold head only before it has been hit.
            if(!holdStarted) {
                painter.setBrush(QColor(150, 220, 255));

                painter.drawRoundedRect(QRectF(x, headY - 8, noteWidth, 16), 5, 5);
            }
        }
        else {
            painter.setPen(QPen(QColor(255, 150, 100), 2));
            painter.setBrush(QColor(230, 95, 85));

            painter.drawRoundedRect(QRectF(x, headY - 9, noteWidth, 18), 5, 5);
        }
    }
}

} // namespace rhythm