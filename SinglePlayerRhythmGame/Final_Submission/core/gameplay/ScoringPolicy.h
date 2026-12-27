#pragma once

#include "Judgement.h"

namespace rhythm {

class ScoringPolicy {
    public:
        virtual ~ScoringPolicy() = default;

        virtual int pointsFor(Judgement judgement) const = 0;
};

} // namespace rhythm