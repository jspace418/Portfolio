#pragma once

namespace rhythm {

class Combo {
    public:
        int value() const noexcept
        {
            return value_;
        }

        void registerHit() noexcept
        {
            ++value_;
        }

        void reset() noexcept
        {
            value_ = 0;
        }

    private:
        int value_ = 0;

};

} // namespace rhythm