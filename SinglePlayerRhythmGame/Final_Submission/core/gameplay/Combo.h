#pragma once

namespace rhythm {

class Combo {
    public:
        int value() const noexcept
        {
            return value_;
        }

        int maxValue() const noexcept
        {
            return maxValue_;
        }

        void registerHit() noexcept
        {
            ++value_;

            if(value_ > maxValue_) {
                maxValue_ = value_;
            }
        }

        void reset() noexcept
        {
            value_ = 0;
        }

    private:
        int value_ = 0;
        int maxValue_ = 0;

};

} // namespace rhythm