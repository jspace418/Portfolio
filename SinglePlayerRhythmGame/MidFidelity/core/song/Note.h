#pragma once

namespace rhythm {

enum class NoteType {
    Tap,
    Hold
};

class Note {
    public:
        explicit Note(int timestampMs) : timestampMs_(timestampMs)
        {

        }
        
        virtual ~Note() = default;

        int timestampMs() const noexcept
        {
            return timestampMs_;
        }
        
        virtual NoteType type() const noexcept = 0;

    private:
        int timestampMs_;
};

} // namespace rhythm
