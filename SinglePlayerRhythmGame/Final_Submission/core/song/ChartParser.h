#pragma once

#include "Chart.h"
#include "NoteFactory.h"
#include "StandardNoteFactory.h"

#include <cstddef>
#include <istream>
#include <stdexcept>
#include <string>
#include <memory>

namespace rhythm {
    
class ChartParseError final : public std::runtime_error {
    public:
        ChartParseError(std::string sourceName, std::size_t lineNumber, const std::string& message);

        const std::string& sourceName() const noexcept
        {
            return sourceName_;
        }

        std::size_t lineNumber() const noexcept
        {
            return lineNumber_;
        }

    private:
        std::string sourceName_;
        std::size_t lineNumber_;
};

class ChartParser {
    public:
        explicit ChartParser(std::shared_ptr<const NoteFactory> noteFactory = std::make_shared<StandardNoteFactory>());

        Chart parse(std::istream& input, const std::string& sourceName = "<stream>") const;

    private:
        std::shared_ptr<const NoteFactory> noteFactory_;
};

} // namespace rhythm
