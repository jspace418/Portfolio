#pragma once

#include "../../core/gameplay/NoteJudgement.h"

#include <gmock/gmock.h>

namespace rhythm {

class MockNoteJudgement : public NoteJudgement {
    public:
        MOCK_METHOD(Judgement, judge, (int timingDiffMs), (const, override));
};

} // namespace rhythm