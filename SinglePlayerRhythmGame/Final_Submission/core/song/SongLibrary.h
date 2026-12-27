#pragma once

#include "Chart.h"

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace rhythm {

struct SongEntry {
    std::string id;
    std::string title;
    std::string composer;
    std::filesystem::path audioPath;

    // Difficulty name -> chart file path
    std::map<std::string, std::filesystem::path> charts;
};

class SongLibrary {
    public:
        explicit SongLibrary(std::filesystem::path songsDirectory);

        std::vector<SongEntry> discover(std::vector<std::string>* warnings = nullptr) const;

        std::shared_ptr<const Chart> loadChart(const SongEntry& song, const std::string& difficulty) const;

    private:
        std::filesystem::path songsDirectory_;
};

} // namespace rhythm