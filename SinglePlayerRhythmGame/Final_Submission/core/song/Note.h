#pragma once

#include <stdexcept>

namespace rhythm {

enum class NoteType {
    Tap,
    Hold
};

class Note {
    public:
        static constexpr int LaneCount = 4;

        Note(int timestampMs, int lane) : timestampMs_(timestampMs), lane_(lane)
        {
            if(timestampMs < 0) {
                throw std::invalid_argument("Note timestamp cannot be negative");
            }

            if(lane < 0 || lane >= LaneCount) {
                throw std::invalid_argument("Note lane must be between 0 and 3");
            }
        }
        
        virtual ~Note() = default;

        int timestampMs() const noexcept
        {
            return timestampMs_;
        }

        int lane() const noexcept
        {
            return lane_;
        }
        
        virtual NoteType type() const noexcept = 0;

    private:
        int timestampMs_;
        int lane_;
};

} // namespace rhythm
