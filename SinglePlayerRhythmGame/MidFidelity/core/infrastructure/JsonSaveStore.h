#pragma once

#include "SaveStore.h"

#include <QString>

#include <optional>
#include <string>

namespace rhythm {

class JsonSaveStore final : public SaveStore {
    public:
        explicit JsonSaveStore(QString directory);

        void save(const Profile& profile) override;

        std::optional<Profile> load(const std::string& playerName) const override;

    private:
        QString filePathFor(const std::string& playerName) const;
        QString directory_;
};

} // namespace rhythm
