#pragma once

namespace rhythm {

class Score {
    public:
        int value() const noexcept
        {
            return value_;
        }

        void add(int points) noexcept
        {
            if(points > 0) {
                value_ += points;
            }
        }

    private:
        int value_ = 0;
};

} // namespace rhythm