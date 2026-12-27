#pragma once

#include <stdexcept>

namespace rhythm {

enum class InputAction {
    Press,
    Release
};

class PlayerInput {
    public:
        PlayerInput(int timestampMs, int lane, InputAction action) : timestampMs_(timestampMs), lane_(lane), action_(action)
        {
            if(timestampMs < 0) {
                throw std::invalid_argument("Input timestamp cannot be negative");
            }

            if(lane < 0 || lane >= 4) {
                throw std::invalid_argument("Input lane must be between 0 and 3");
            }
        }

        int timestampMs() const noexcept
        {
            return timestampMs_;
        }

        int lane() const noexcept
        {
            return lane_;
        }

        InputAction action() const noexcept
        {
            return action_;
        }
    
    private:
        int timestampMs_;
        int lane_;
        InputAction action_;
};


} // namespace rhythm