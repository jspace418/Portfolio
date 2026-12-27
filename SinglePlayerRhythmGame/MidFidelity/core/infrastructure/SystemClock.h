#pragma once

#include "Clock.h"

#include <chrono>

namespace rhythm {

class SystemClock final : public Clock {
    public:
        SystemClock() noexcept : startTime_(std::chrono::steady_clock::now())
        {

        }

        int nowMs() const noexcept override
        {
            const auto elapsed = std::chrono::steady_clock::now() - startTime_;

            return static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
        }

    private:
        std::chrono::steady_clock::time_point startTime_;
};

} // namespace rhythm
