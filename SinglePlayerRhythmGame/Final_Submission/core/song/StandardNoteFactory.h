#pragma once

#include "NoteFactory.h"
#include "TapNote.h"
#include "HoldNote.h"

#include <memory>

namespace rhythm {

class StandardNoteFactory final : public NoteFactory {
    public:
        std::unique_ptr<Note> createTapNote(int timestampMs, int lane) const override
        {
            return std::make_unique<TapNote>(timestampMs, lane);
        }

        std::unique_ptr<Note> createHoldNote(int timestampMs, int durationMs, int lane) const override
        {
            return std::make_unique<HoldNote>(timestampMs, durationMs, lane);
        }
};

} // namespace rhythm