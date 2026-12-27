#pragma once

#include "Profile.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace rhythm {

class Progression {
    public:
        explicit Progression(Profile& profile) noexcept : profile_(profile)
        {

        }

        void recordResult(SongResult result)
        {
            profile_.addResult(std::move(result));
        }

        void unlockSong(const std::string& songId)
        {
            if(songId.empty()) {
                throw std::invalid_argument("Can't unlock a song with an empty ID");
            }

            profile_.unlockSong(songId);
        }

        bool canSelectSong(const std::string& songId) const
        {
            return profile_.isSongUnlocked(songId);
        }

        const Profile& profile() const noexcept
        {
            return profile_;
        }

    private:
        Profile& profile_;
};

} // namespace rhythm
