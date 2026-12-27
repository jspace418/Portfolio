#pragma once

#include "Note.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <vector>

namespace rhythm {

class Chart {
    public:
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
    
    private:
        std::vector<std::unique_ptr<Note>> notes_;
};


} // namespace rhythm