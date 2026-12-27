#pragma once

#include "NoteJudgement.h"

#include <cstdlib>

namespace rhythm {

class NormalJudgement final : public NoteJudgement {
    public:
        Judgement judge(int timingDiffMs) const override
        {
            const int diff = std::abs(timingDiffMs);

            if(diff <= 50) {
                return Judgement::Perfect;
            }

            if(diff <= 75) {
                return Judgement::Great;
            }

            if(diff <= 100) {
                return Judgement::Good;
            }

            return Judgement::Miss;
        }
};

} // namespace rhtyhm