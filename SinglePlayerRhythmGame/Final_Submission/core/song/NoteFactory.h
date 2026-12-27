#pragma once

#include "Note.h"

#include <memory>

namespace rhythm {

class NoteFactory {
    public:
        virtual ~NoteFactory() = default;

        virtual std::unique_ptr<Note> createTapNote(int timestampMs, int lane) const = 0;

        virtual std::unique_ptr<Note> createHoldNote(int timestampMs, int durationMs, int lane) const = 0;
};

} // namespace rhythm