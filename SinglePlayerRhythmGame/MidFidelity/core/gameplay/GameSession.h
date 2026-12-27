#pragma once

#include "Combo.h"
#include "Score.h"
#include "GameState.h"
#include "NoteJudge.h"
#include "PlayerInput.h"

#include "../song/Song.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rhythm {

class GameSession {
    public:
        GameSession(std::shared_ptr<const Song> song, NoteJudge noteJudge) 
        : song_(std::move(song)), noteJudge_(std::move(noteJudge)), state_(std::make_unique<PreparingState>()), judgedNotes_(song_ ? song_->chart().noteCount() : 0, false)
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
            if(!transition(state_->start())) {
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

        bool update(int currentTimeMs)
        {
            if(status() != SessionStatus::Playing) {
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

                const int noteTimeMs = notes[i]->timestampMs();

                // A note becomes miss after 100ms late window
                if(static_cast<long long>(currentTimeMs) > static_cast<long long>(noteTimeMs) + 100) {
                    noteJudge_.resolve(noteTimeMs, noteTimeMs + 101, score_, combo_);

                    judgedNotes_[i] = true;
                }
            }

            finishIfComplete();
            return true;
        }

        std::optional<Judgement> submitInput(const PlayerInput& input)
        {
            if(status() != SessionStatus::Playing) {
                return std::nullopt;
            }

            const int inputTimeMs = input.timestampMs();

            if(lastUpdateTimeMs_ && inputTimeMs < *lastUpdateTimeMs_) {
                return std::nullopt;
            }

            // Expire overdue notes before processing current input
            if(!update(inputTimeMs)) {
                return std::nullopt;
            }

            if(status() != SessionStatus::Playing) {
                return std::nullopt;
            }

            const auto& notes = song_->chart().notes();

            std::optional<std::size_t> closestIndex;
            long long closestDifference = 101;

            for(std::size_t i = 0; i < notes.size(); ++i) {
                if(judgedNotes_[i]) {
                    continue;
                }

                const long long difference = static_cast<long long>(inputTimeMs) - notes[i]->timestampMs();
                const long long absoluteDifference = difference < 0 ? -difference : difference;

                if(absoluteDifference <= 100 && absoluteDifference < closestDifference) {
                    closestDifference = absoluteDifference;
                    closestIndex = i;
                }
            }

            if(!closestIndex) {
                return std::nullopt;
            }

            const int noteTimeMs = notes[*closestIndex]->timestampMs();

            const Judgement result = noteJudge_.resolve(noteTimeMs, inputTimeMs, score_, combo_);

            judgedNotes_[*closestIndex] = true;

            finishIfComplete();
            return result;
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

    private:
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
            if(remainingNoteCount() == 0 && status() == SessionStatus::Playing) {
                transition(state_->finish());
            }
        }

        std::shared_ptr<const Song> song_;
        NoteJudge noteJudge_;

        std::unique_ptr<GameState> state_;

        Score score_;
        Combo combo_;

        std::vector<bool> judgedNotes_;
        std::optional<int> lastUpdateTimeMs_;
};


} // namespace rhythm