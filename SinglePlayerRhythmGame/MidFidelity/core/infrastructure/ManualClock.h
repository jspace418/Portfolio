#pragma once

#include "Clock.h"

#include <stdexcept>

namespace rhythm {

class ManualClock final : public Clock {
    public:
        explicit ManualClock(int initialTimeMs = 0) : currentTimeMs_(initialTimeMs)
        {
            if(initialTimeMs < 0) {
                throw std::invalid_argument("Initial clock time can't be negative");
            }
        }

        int nowMs() const noexcept override
        {
            return currentTimeMs_;
        }

        void advance(int ms)
        {
            if(ms < 0) {
                throw std::invalid_argument("Clock can't advance by a negative duration");
            }

            currentTimeMs_ += ms;
        }

    private:
        int currentTimeMs_;
};

} // namespace rhythm