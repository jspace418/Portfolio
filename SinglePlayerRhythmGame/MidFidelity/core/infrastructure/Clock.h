#pragma once

namespace rhythm {

class Clock {
    public:
        virtual ~Clock() = default;

        // Returns elapsed ms from the clock's chosen starting point
        virtual int nowMs() const noexcept = 0;
};

} // namespace rhythm