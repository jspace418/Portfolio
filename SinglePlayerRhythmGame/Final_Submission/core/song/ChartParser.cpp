#include "ChartParser.h"

#include <charconv>
#include <cctype>
#include <limits>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace rhythm {
namespace {

std::string trim(const std::string& value)
{
    std::size_t first = 0;

    while(first < value.size() && std::isspace(static_cast<unsigned char>(value[first]))) {
        ++first;
    }

    std::size_t last = value.size();

    while(last > first && std::isspace(static_cast<unsigned char>(value[last - 1]))) {
        --last;
    }

    return value.substr(first, last - first);
}

int parseInteger(const std::string& text, const std::string& field, const std::string& sourceName, std::size_t lineNumber)
{
    if(text.empty()) {
        throw ChartParseError(sourceName, lineNumber, "missing integer for '" + field + "'");
    }

    int value = 0;

    const char* begin = text.data();
    const char* end = begin + text.size();

    const auto result = std::from_chars(begin, end, value);

    if(result.ec != std::errc{} || result.ptr != end) {
        throw ChartParseError(sourceName, lineNumber, "invalid integer for '" + field + "': '" + text + "'");
    }

    return value;
}

std::vector<std::string> splitCsv(const std::string& line)
{
    std::vector<std::string> fields;

    std::size_t start = 0;

    while(true) {
        const std::size_t comma = line.find(',', start);

        if(comma == std::string::npos) {
            fields.push_back(trim(line.substr(start)));
            break;
        }

        fields.push_back(trim(line.substr(start, comma - start)));

        start = comma + 1;
    }

    return fields;
}

} // namespace

ChartParseError::ChartParseError(std::string sourceName, std::size_t lineNumber, const std::string& message) : std::runtime_error(sourceName + ": line " + std::to_string(lineNumber) + ": " + message), sourceName_(std::move(sourceName)), lineNumber_(lineNumber)
{

}

ChartParser::ChartParser(std::shared_ptr<const NoteFactory> noteFactory) : noteFactory_(std::move(noteFactory))
{
    if(!noteFactory_) {
        throw std::invalid_argument("ChartParser requires a NoteFactory");
    }
}

Chart ChartParser::parse(std::istream& input, const std::string& sourceName) const
{
    constexpr const char* ExpectedHeader = "RHYTHM_CHART 1";

    std::string line;
    std::size_t lineNumber = 0;

    bool headerRead = false;
    bool notesStarted = false;

    bool difficultyRead = false;
    bool lanesRead = false;
    bool offsetRead = false;

    std::string difficulty;
    int lanes = 0;
    int offsetMs = 0;

    std::optional<int> previousTimestampMs;

    std::vector<std::unique_ptr<Note>> parsedNotes;

    while(std::getline(input, line)) {
        ++lineNumber;

        const std::string content = trim(line);

        if(content.empty() || content.front() == '#') {
            continue;
        }

        if(!headerRead) {
            if(content != ExpectedHeader) {
                throw ChartParseError(sourceName, lineNumber, "expected header 'RHYTHM_CHART 1'");
            }

            headerRead = true;
            continue;
        }

        if(content.find('=') != std::string::npos && !notesStarted) {
            const std::size_t equals = content.find('=');

            const std::string key = trim(content.substr(0, equals));
            const std::string value = trim(content.substr(equals + 1));

            if(key == "difficulty") {
                if(difficultyRead) {
                    throw ChartParseError(sourceName, lineNumber, "duplicate difficulty field");
                }

                if(value.empty()) {
                    throw ChartParseError(sourceName, lineNumber, "difficulty cannot be empty");
                }

                difficulty = value;
                difficultyRead = true;
            }
            else if(key == "lanes") {
                if(lanesRead) {
                    throw ChartParseError(sourceName, lineNumber, "duplicate lanes field");
                }

                lanes = parseInteger(value, "lanes", sourceName, lineNumber);

                if(lanes != Note::LaneCount) {
                    throw ChartParseError(sourceName, lineNumber, "this game requires exactly 4 lanes");
                }

                lanesRead = true;
            }
            else if(key == "offset_ms") {
                if(offsetRead) {
                    throw ChartParseError(sourceName, lineNumber, "duplicate offset_ms field");
                }

                offsetMs = parseInteger(value, "offset_ms", sourceName, lineNumber);

                offsetRead = true;
            }
            else {
                throw ChartParseError(sourceName, lineNumber, "unknown chart field '" + key + "'");
            }

            continue;
        }

        if(!difficultyRead || !lanesRead || !offsetRead) {
            throw ChartParseError(sourceName, lineNumber, "all metadata fields must appear before the first note");
        }

        notesStarted = true;

        const auto fields = splitCsv(content);

        if(fields.size() != 4) {
            throw ChartParseError(sourceName, lineNumber, "note must have exactly 4 comma-separated fields");
        }

        const std::string& type = fields[0];

        const int lane = parseInteger(fields[1], "lane", sourceName, lineNumber);

        const int timestampMs = parseInteger(fields[2], "time_ms", sourceName, lineNumber);

        const int durationMs = parseInteger(fields[3], "duration_ms", sourceName, lineNumber);

        if(lane < 0 || lane >= lanes) {
            throw ChartParseError(sourceName, lineNumber, "lane must be between 0 and 3");
        }

        if(timestampMs < 0) {
            throw ChartParseError(sourceName, lineNumber, "time_ms cannot be negative");
        }

        if(previousTimestampMs &&
           timestampMs < *previousTimestampMs) {
            throw ChartParseError(sourceName, lineNumber, "notes must be ordered by nondecreasing time_ms");
        }

        previousTimestampMs = timestampMs;

        if(type == "tap") {
            if(durationMs != 0) {
                throw ChartParseError(sourceName, lineNumber, "tap note duration_ms must be 0");
            }

            parsedNotes.push_back(noteFactory_->createTapNote(timestampMs, lane));
        }
        else if(type == "hold") {
            if(durationMs <= 0) {
                throw ChartParseError(sourceName, lineNumber, "hold note duration_ms must be positive");
            }

            if(timestampMs > std::numeric_limits<int>::max() - durationMs) {
                throw ChartParseError(sourceName, lineNumber, "hold note end time exceeds supported range");
            }

            parsedNotes.push_back(noteFactory_->createHoldNote(timestampMs, durationMs, lane));
        }
        else {
            throw ChartParseError(sourceName, lineNumber, "unknown note type '" + type + "'");
        }
    }

    if(input.bad()) {
        throw ChartParseError(sourceName, lineNumber + 1, "I/O error while reading chart");
    }

    if(!headerRead) {
        throw ChartParseError(sourceName, 1, "chart is empty or missing its header");
    }

    if(!difficultyRead || !lanesRead || !offsetRead) {
        throw ChartParseError(sourceName, lineNumber + 1, "missing required metadata: difficulty, lanes, offset_ms");
    }

    if(parsedNotes.empty()) {
        throw ChartParseError(sourceName, lineNumber + 1, "chart must contain at least one note");
    }

    Chart chart(std::move(difficulty), offsetMs);

    for(auto& note : parsedNotes) {
        chart.addNote(std::move(note));
    }

    return chart;
}

} // namespace rhythm