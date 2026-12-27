#pragma once

namespace rhythm {

class PlayerInput {
    public:
        explicit PlayerInput(int timestampeMs) noexcept : timestampMs_(timestampeMs)
        {

        }

        int timestampMs() const noexcept
        {
            return timestampMs_;
        }
    
    private:
        int timestampMs_;
};


} // namespace rhythm