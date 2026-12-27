#include "SongLibrary.h"
#include "ChartParser.h"

#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace rhythm {
namespace {

std::string trimText(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t\r\n");

    if(first == std::string::npos) {
        return {};
    }

    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::map<std::string, std::string> readMetadata(const std::filesystem::path& path)
{
    std::ifstream file(path);

    if(!file) {
        throw std::runtime_error("Cannot open metadata file: " + path.string());
    }

    std::map<std::string, std::string> values;
    std::string line;
    std::size_t lineNumber = 0;

    while(std::getline(file, line)) {
        ++lineNumber;
        line = trimText(line);

        if(line.empty() || line.front() == '#') {
            continue;
        }

        const auto equals = line.find('=');

        if(equals == std::string::npos) {
            throw std::runtime_error(path.string() + ": line " + std::to_string(lineNumber) + ": expected key=value");
        }

        const std::string key = trimText(line.substr(0, equals));

        const std::string value = trimText(line.substr(equals + 1));

        if(key.empty() || value.empty()) {
            throw std::runtime_error(path.string() + ": line " + std::to_string(lineNumber) + ": key and value cannot be empty");
        }

        if(!values.emplace(key, value).second) {
            throw std::runtime_error(path.string() + ": line " + std::to_string(lineNumber) + ": duplicate field '" + key + "'");
        }
    }

    if(file.bad()) {
        throw std::runtime_error("Error reading metadata file: " + path.string());
    }

    return values;
}

std::string requiredField(const std::map<std::string, std::string>& values, const std::string& key)
{
    const auto it = values.find(key);

    if(it == values.end() || it->second.empty()) {
        throw std::runtime_error("Missing required metadata field '" + key + "'");
    }

    return it->second;
}

bool isSafeRelativePath(const std::filesystem::path& path)
{
    if(path.empty() || path.is_absolute()) {
        return false;
    }

    for(const auto& part : path) {
        if(part == "..") {
            return false;
        }
    }

    return true;
}

} // namespace

SongLibrary::SongLibrary(std::filesystem::path songsDirectory) : songsDirectory_(std::move(songsDirectory))
{

}

std::vector<SongEntry> SongLibrary::discover(std::vector<std::string>* warnings) const
{
    std::vector<SongEntry> songs;

    std::error_code error;

    if(!std::filesystem::exists(songsDirectory_, error) || !std::filesystem::is_directory(songsDirectory_, error)) {
        if(warnings) {
            warnings->push_back("Songs directory does not exist: " + songsDirectory_.string());
        }

        return songs;
    }

    for(const auto& directory : std::filesystem::directory_iterator(songsDirectory_, error)) {
        if(error) {
            if(warnings) {
                warnings->push_back("Could not list songs directory: " + error.message());
            }

            break;
        }

        if(!directory.is_directory()) {
            continue;
        }

        try {
            const auto songDirectory = directory.path();

            const auto metadata = readMetadata(songDirectory / "song.txt");

            SongEntry entry;

            entry.id = requiredField(metadata, "id");
            entry.title = requiredField(metadata, "title");
            entry.composer = requiredField(metadata, "composer");

            const std::filesystem::path audioRelative = requiredField(metadata, "audio");

            if(!isSafeRelativePath(audioRelative)) {
                throw std::runtime_error("Audio path must be a safe relative path");
            }

            entry.audioPath = songDirectory / audioRelative;

            if(!std::filesystem::is_regular_file(entry.audioPath)) {
                throw std::runtime_error("Audio file does not exist: " + entry.audioPath.string());
            }

            const auto chartsDirectory = songDirectory / "charts";

            if(!std::filesystem::is_directory(chartsDirectory)) {
                throw std::runtime_error("Missing charts directory: " + chartsDirectory.string());
            }

            for(const auto& chartFile : std::filesystem::directory_iterator(chartsDirectory)) {
                if(!chartFile.is_regular_file() || chartFile.path().extension() != ".chart") {
                    continue;
                }

                std::ifstream input(chartFile.path());

                if(!input) {
                    throw std::runtime_error("Cannot open chart: " + chartFile.path().string());
                }

                Chart chart = ChartParser{}.parse(input, chartFile.path().string());

                const std::string difficulty = chart.difficulty();

                if(!entry.charts.emplace(difficulty, chartFile.path()).second) {
                    throw std::runtime_error("Duplicate difficulty '" + difficulty + "' in song " + entry.title);
                }
            }

            if(entry.charts.empty()) {
                throw std::runtime_error("Song has no valid .chart files");
            }

            songs.push_back(std::move(entry));
        }
        catch(const std::exception& exception) {
            if(warnings) {
                warnings->push_back(directory.path().filename().string() + ": " + exception.what());
            }
        }
    }

    return songs;
}

std::shared_ptr<const Chart> SongLibrary::loadChart(const SongEntry& song, const std::string& difficulty) const
{
    const auto it = song.charts.find(difficulty);

    if(it == song.charts.end()) {
        throw std::runtime_error("Difficulty '" + difficulty + "' is not available for " + song.title);
    }

    std::ifstream input(it->second);

    if(!input) {
        throw std::runtime_error("Cannot open chart file: " + it->second.string());
    }

    Chart chart = ChartParser{}.parse(input, it->second.string());

    if(chart.difficulty() != difficulty) {
        throw std::runtime_error("Chart difficulty changed since song discovery");
    }

    return std::make_shared<Chart>(std::move(chart));
}

} // namespace rhythm