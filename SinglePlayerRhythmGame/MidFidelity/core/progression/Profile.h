#pragma once

#include "SongResult.h"

#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
#include <stdexcept>
#include <cstddef>

namespace rhythm {

class Profile {
    public:
        explicit Profile(std::string playerName) : playerName_(std::move(playerName))
        {
            if(playerName_.empty()) {
                throw std::invalid_argument("Player name can't be empty");
            }
        }

        const std::string& playerName() const noexcept
        {
            return playerName_;
        }

        void addResult(SongResult result)
        {
            results_.push_back(std::move(result));
        }

        const std::vector<SongResult>& results() const noexcept
        {
            return results_;
        }

        void unlockSong(const std::string& songId)
        {
            if(!songId.empty()) {
                unlockedSongs_.insert(songId);
            }
        }

        bool isSongUnlocked(const std::string& songId) const
        {
            return unlockedSongs_.find(songId) != unlockedSongs_.end();
        }

        const std::unordered_set<std::string>& unlockedSongs() const noexcept
        {
            return unlockedSongs_;
        }

        std::size_t resultCount() const noexcept
        {
            return results_.size();
        }

    private:
        std::string playerName_;
        std::vector<SongResult> results_;
        std::unordered_set<std::string> unlockedSongs_;
};

} // namespace rhythm