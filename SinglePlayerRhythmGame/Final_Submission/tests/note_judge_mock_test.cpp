#include "../core/gameplay/NoteJudge.h"
#include "../core/gameplay/Score.h"
#include "../core/gameplay/Combo.h"

#include "mocks/MockNoteJudgement.h"
#include "mocks/MockScoringPolicy.h"

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <memory>

namespace rhythm {
namespace {

using ::testing::Return;

TEST(NoteJudgeMockTest, UsesInjectedJudgementAndScoringPolicies)
{
    auto mockJudgement = std::make_shared<MockNoteJudgement>();
    auto mockScoring = std::make_shared<MockScoringPolicy>();

    EXPECT_CALL(*mockJudgement, judge(25)).WillOnce(Return(Judgement::Perfect));

    EXPECT_CALL(*mockScoring, pointsFor(Judgement::Perfect)).WillOnce(Return(1200));

    NoteJudge noteJudge(mockJudgement, mockScoring);

    Score score;
    Combo combo;

    const Judgement result = noteJudge.resolveDifference(25, score, combo);

    EXPECT_EQ(result, Judgement::Perfect);
    EXPECT_EQ(score.value(), 1200);
    EXPECT_EQ(combo.value(), 1);
}

TEST(NoteJudgeMockTest, ResetsComboWhenJudgementIsMiss)
{
    auto mockJudgement = std::make_shared<MockNoteJudgement>();
    auto mockScoring = std::make_shared<MockScoringPolicy>();

    EXPECT_CALL(*mockJudgement, judge(110)).WillOnce(Return(Judgement::Miss));

    EXPECT_CALL(*mockScoring, pointsFor(Judgement::Miss)).WillOnce(Return(0));

    NoteJudge noteJudge(mockJudgement, mockScoring);

    Score score;
    Combo combo;

    combo.registerHit();
    combo.registerHit();

    const Judgement result =  noteJudge.resolveDifference(110, score, combo);

    EXPECT_EQ(result, Judgement::Miss);
    EXPECT_EQ(combo.value(), 0);
    EXPECT_EQ(combo.maxValue(), 2);
}

} // namespace
} // namespace rhythm