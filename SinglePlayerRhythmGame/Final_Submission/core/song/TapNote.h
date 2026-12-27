#pragma once

#include "Note.h"

namespace rhythm {

class TapNote final : public Note {
    public:
        explicit TapNote(int timestampMs, int lane = 0) : Note(timestampMs, lane)
        {

        }

        NoteType type() const noexcept override
        {
            return NoteType::Tap;
        }
};

} // namespace rhythm