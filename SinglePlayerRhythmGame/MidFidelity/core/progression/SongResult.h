#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace rhythm {

class SongResult {
    public:
        SongResult(std::string songId, int score, int maxCombo, double accuracy) : songId_(std::move(songId)), score_(score), maxCombo_(maxCombo), accuracy_(accuracy)
        {
            if(songId_.empty()) {
                throw std::invalid_argument("Song ID can't be empty");
            }

            if(score < 0 || maxCombo < 0) {
                throw std::invalid_argument("Score and Combo can't be negative");
            }

            if(accuracy < 0.0 || accuracy > 100.0) {
                throw std::invalid_argument("Accuracy must be between 0 and 100");
            }
        }

        const std::string& songId() const noexcept
        {
            return songId_;
        }

        int score() const noexcept
        {
            return score_;
        }

        int maxCombo() const noexcept
        {
            return maxCombo_;
        }

        double accuracy() const noexcept
        {
            return accuracy_;
        }

    private:
        std::string songId_;
        int score_;
        int maxCombo_;
        double accuracy_;
};

} // namespace rhythm