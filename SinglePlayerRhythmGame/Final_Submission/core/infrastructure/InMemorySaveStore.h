#pragma once

#include "SaveStore.h"

#include <optional>
#include <string>
#include <unordered_map>

namespace rhythm {

class InMemorySaveStore final : public SaveStore {
    public:
        void save(const Profile& profile) override
        {
            profiles_.insert_or_assign(profile.playerName(), profile);
        }

        std::optional<Profile> load(const std::string& playerName) const override
        {
            const auto it = profiles_.find(playerName);

            if(it == profiles_.end()) {
                return std::nullopt;
            }

            return it->second;
        }

    private:
        std::unordered_map<std::string, Profile> profiles_;
};

} // namespace rhythm
