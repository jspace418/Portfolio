#pragma once

#include "Note.h"

namespace rhythm {

class TapNote final : public Note {
    public:
        explicit TapNote(int timestampMs) : Note(timestampMs)
        {

        }

        NoteType type() const noexcept override
        {
            return NoteType::Tap;
        }
};

} // namespace rhythm