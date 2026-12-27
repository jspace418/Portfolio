#pragma once

#include "Note.h"
#include <stdexcept>

namespace rhythm {

class HoldNote final : public Note {
    public:
        HoldNote(int timestampMs, int durationMs) : Note(timestampMs), durationMs_(durationMs)
        {
            if(durationMs <= 0) {
                throw std::invalid_argument("Hold note duration must be positive");
            }
        }

        int durationMs() const noexcept
        {
            return durationMs_;
        }

        int endTimestampMs() const noexcept
        {
            return timestampMs() + durationMs_;
        }

        NoteType type() const noexcept override
        {
            return NoteType::Hold;
        }
    
    private:
        int durationMs_;

};

} // namespace rhythm