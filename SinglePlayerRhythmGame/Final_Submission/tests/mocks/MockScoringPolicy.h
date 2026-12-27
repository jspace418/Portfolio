#pragma once

#include "../../core/gameplay/ScoringPolicy.h"

#include <gmock/gmock.h>

namespace rhythm {

class MockScoringPolicy : public ScoringPolicy {
    public:
        MOCK_METHOD(int, pointsFor, (Judgement judgement), (const, override));
};

} // namespace rhythm