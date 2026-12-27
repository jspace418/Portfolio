#pragma once

#include "ScoringPolicy.h"

namespace rhythm {

class StandardScoringPolicy final : public ScoringPolicy {
    public:
        int pointsFor(Judgement judgement) const override
        {
            switch(judgement) {
                case Judgement::Perfect:
                    return 1000;

                case Judgement::Great:
                    return 750;
                
                case Judgement::Good:
                    return 500;
                
                case Judgement::Miss:
                    return 0;
            }

            return 0;
        }
};

} // namespace rhythm