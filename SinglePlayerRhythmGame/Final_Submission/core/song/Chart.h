#pragma once

#include "Note.h"

#include <memory>
#include <stdexcept>
#include <vector>
#include <cstddef>
#include <string>
#include <utility>

namespace rhythm {

class Chart {
    public:
        explicit Chart(std::string difficulty = "Unspecified", int offsetMs = 0) : difficulty_(std::move(difficulty)), offsetMs_(offsetMs)
        {
            if(difficulty_.empty()) {
                throw std::invalid_argument("Difficulty cannot be empty");
            }
        }

        void addNote(std::unique_ptr<Note> note)
        {
            if (!note) {
                throw std::invalid_argument("Cannot add null note to a chart.");
            }

            const int timestamp = note->timestampMs();

            if(!notes_.empty() && timestamp < notes_.back()->timestampMs()) {
                throw std::invalid_argument("Chart notes must be added in timestamp order.");
            }

            notes_.push_back(std::move(note));
        }

        const std::vector<std::unique_ptr<Note>>& notes() const noexcept
        {
            return notes_;
        }

        std::size_t noteCount() const noexcept
        {
            return notes_.size();
        }

        const std::string& difficulty() const noexcept
        {
            return difficulty_;
        }

        int offsetMs() const noexcept
        {
            return offsetMs_;
        }

        static constexpr int laneCount() noexcept
        {
            return Note::LaneCount;
        }
    
    private:
        std::vector<std::unique_ptr<Note>> notes_;
        std::string difficulty_;
        int offsetMs_;
};


} // namespace rhythm