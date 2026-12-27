#pragma once

#include "Judgement.h"

namespace rhythm {

class NoteJudgement {
    public:
        virtual ~NoteJudgement() = default;
        
        virtual Judgement judge(int timingDiffMs) const = 0;

};

} // namespace rhythm