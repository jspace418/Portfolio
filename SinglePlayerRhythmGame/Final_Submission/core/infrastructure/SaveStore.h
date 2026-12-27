#pragma once

#include "../progression/Profile.h"

#include <optional>
#include <string>

namespace rhythm {

class SaveStore {
    public:
        virtual ~SaveStore() = default;

        virtual void save(const Profile& profile) = 0;

        // Returns an empty optional if no profile with that name exists
        virtual std::optional<Profile> load(const std::string& playerName) const = 0;
};

} // namespace rhythm