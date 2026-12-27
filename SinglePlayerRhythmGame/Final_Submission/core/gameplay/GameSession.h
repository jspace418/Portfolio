#pragma once

#include "Combo.h"
#include "Score.h"
#include "GameState.h"
#include "NoteJudge.h"
#include "PlayerInput.h"
#include "Judgement.h"

#include "../song/HoldNote.h"
#include "../song/Song.h"

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rhythm {

class GameSession {
public:
    GameSession(std::shared_ptr<const Song> song, NoteJudge noteJudge) : song_(std::move(song)), noteJudge_(std::move(noteJudge)), state_(std::make_unique<PreparingState>()), judgedNotes_(song_ ? song_->chart().noteCount() : 0, false), startedHolds_(song_ ? song_->chart().noteCount() : 0, false)
    {
        if(!song_) {
            throw std::invalid_argument("GameSession requires a song");
        }
    }

    SessionStatus status() const noexcept
    {
        return state_->status();
    }

    bool start()
    {
        if (!transition(state_->start())) {
            return false;
        }

        finishIfComplete();
        return true;
    }

    bool pause()
    {
        return transition(state_->pause());
    }

    bool resume()
    {
        return transition(state_->resume());
    }

    bool finish()
    {
        return transition(state_->finish());
    }

    // Process notes whose timing windows have expired.
    bool update(int currentTimeMs)
    {
        if(status() != SessionStatus::Playing || currentTimeMs < 0) {
            return false;
        }

        if(lastUpdateTimeMs_ && currentTimeMs < *lastUpdateTimeMs_) {
            return false;
        }

        lastUpdateTimeMs_ = currentTimeMs;

        const auto& notes = song_->chart().notes();

        for(std::size_t i = 0; i < notes.size(); ++i) {
            if(judgedNotes_[i]) {
                continue;
            }

            // A hold that has started is judged at its end,
            // not at its starting timestamp.
            if(startedHolds_[i]) {
                const auto& hold = static_cast<const HoldNote&>(*notes[i]);

                const long long endTime = hold.endTimestampMs();

                if(static_cast<long long>(currentTimeMs) > endTime + 100) {
                    recordJudgement(0);
                    judgedNotes_[i] = true;
                    startedHolds_[i] = false;
                }

                continue;
            }

            const long long noteTime = notes[i]->timestampMs();

            // The note was not hit within its late window.
            if(static_cast<long long>(currentTimeMs) > noteTime + 100) {
                recordJudgement(101);
                judgedNotes_[i] = true;
            }
        }

        finishIfComplete();
        return true;
    }

    // Process a key press or release.
    std::optional<Judgement> submitInput(const PlayerInput& input)
    {
        if(status() != SessionStatus::Playing) {
            return std::nullopt;
        }

        if(lastUpdateTimeMs_ && input.timestampMs() < *lastUpdateTimeMs_) {
            return std::nullopt;
        }

        // Expire overdue notes before handling the new input.
        if(!update(input.timestampMs())) {
            return std::nullopt;
        }

        if(status() != SessionStatus::Playing) {
            return std::nullopt;
        }

        if(input.action() == InputAction::Press) {
            return handlePress(input);
        }

        return handleRelease(input);
    }

    const Score& score() const noexcept
    {
        return score_;
    }

    const Combo& combo() const noexcept
    {
        return combo_;
    }

    const Song& song() const noexcept
    {
        return *song_;
    }

    std::size_t judgedNoteCount() const noexcept
    {
        std::size_t count = 0;

        for(bool judged : judgedNotes_) {
            if(judged) {
                ++count;
            }
        }

        return count;
    }

    std::size_t remainingNoteCount() const noexcept
    {
        return judgedNotes_.size() - judgedNoteCount();
    }

    std::size_t judgementCount(Judgement judgement) const noexcept
    {
        return judgementCounts_[static_cast<std::size_t>(judgement)];
    }

    bool isNoteJudged(std::size_t index) const noexcept
    {
        return index < judgedNotes_.size() && judgedNotes_[index];
    }

    bool isHoldStarted(std::size_t index) const noexcept
    {
        return index < startedHolds_.size() && startedHolds_[index];
    }

private:
    std::optional<Judgement> handlePress(const PlayerInput& input)
    {
        const auto& notes = song_->chart().notes();

        std::optional<std::size_t> closestIndex;
        long long closestDifference = 101;

        for(std::size_t i = 0; i < notes.size(); ++i) {
            if(judgedNotes_[i] || startedHolds_[i]) {
                continue;
            }

            // Only consider notes in the pressed lane.
            if(notes[i]->lane() != input.lane()) {
                continue;
            }

            const long long difference = static_cast<long long>(input.timestampMs()) - notes[i]->timestampMs();

            const long long absoluteDifference = difference < 0 ? -difference : difference;

            if(absoluteDifference <= 100 && absoluteDifference < closestDifference) {
                closestDifference = absoluteDifference;
                closestIndex = i;
            }
        }

        if(!closestIndex) {
            return std::nullopt;
        }

        const std::size_t index = *closestIndex;
        const auto& note = notes[index];

        if(note->type() == NoteType::Hold) {
            // A hold is not scored when pressed. It is scored
            // when released successfully or automatically completed.
            startedHolds_[index] = true;
            return std::nullopt;
        }

        const Judgement result = recordJudgement(input.timestampMs() - note->timestampMs());

        judgedNotes_[index] = true;

        finishIfComplete();
        return result;
    }

    std::optional<Judgement> handleRelease(const PlayerInput& input)
    {
        const auto& notes = song_->chart().notes();

        // Find the active hold in the released lane.
        for(std::size_t i = 0; i < notes.size(); ++i) {
            if(!startedHolds_[i] || judgedNotes_[i]) {
                continue;
            }

            if(notes[i]->lane() != input.lane()) {
                continue;
            }

            const auto& hold = static_cast<const HoldNote&>(*notes[i]);

            const long long endTime = hold.endTimestampMs();

            const long long difference = static_cast<long long>(input.timestampMs()) - endTime;

            // Releasing before the end window is a Miss.
            if(difference < -100) {
                const Judgement result = recordJudgement(-101);

                judgedNotes_[i] = true;
                startedHolds_[i] = false;

                finishIfComplete();
                return result;
            }

            // Releasing after the end window is normally handled
            // by update(), which automatically completes the hold.
            if(difference > 100) {
                return std::nullopt;
            }

            // Release occurred within the hold's end window.
            const Judgement result = recordJudgement(static_cast<int>(difference));

            judgedNotes_[i] = true;
            startedHolds_[i] = false;

            finishIfComplete();
            return result;
        }

        // No active hold was found in this lane.
        return std::nullopt;
    }

    Judgement recordJudgement(int timingDifferenceMs)
    {
        const Judgement result = noteJudge_.resolveDifference(timingDifferenceMs, score_, combo_);

        ++judgementCounts_[static_cast<std::size_t>(result)];

        return result;
    }

    bool transition(std::unique_ptr<GameState> nextState)
    {
        if(!nextState) {
            return false;
        }

        state_ = std::move(nextState);
        return true;
    }

    void finishIfComplete()
    {
        if(remainingNoteCount() == 0 &&
            status() == SessionStatus::Playing) {
            transition(state_->finish());
        }
    }

    std::shared_ptr<const Song> song_;
    NoteJudge noteJudge_;

    std::unique_ptr<GameState> state_;

    Score score_;
    Combo combo_;

    std::vector<bool> judgedNotes_;
    std::vector<bool> startedHolds_;

    std::array<std::size_t, 4> judgementCounts_{};

    std::optional<int> lastUpdateTimeMs_;
};

} // namespace rhythm