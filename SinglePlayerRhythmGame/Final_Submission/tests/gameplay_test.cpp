#include "../core/gameplay/Combo.h"
#include "../core/gameplay/NoteJudge.h"
#include "../core/gameplay/NormalJudgement.h"
#include "../core/gameplay/Score.h"
#include "../core/gameplay/StandardScoringPolicy.h"

#include <gtest/gtest.h>

#include <climits>
#include <memory>
#include <stdexcept>

namespace rhythm {
namespace {

// NormalJudgement tests

class NormalJudgementTest : public ::testing::Test {
    protected:
        NormalJudgement judgement_;
};

TEST_F(NormalJudgementTest, JudgesPerfectWithin50Milliseconds)
{
    EXPECT_EQ(judgement_.judge(0), Judgement::Perfect);
    EXPECT_EQ(judgement_.judge(25), Judgement::Perfect);
    EXPECT_EQ(judgement_.judge(-25), Judgement::Perfect);
    EXPECT_EQ(judgement_.judge(50), Judgement::Perfect);
    EXPECT_EQ(judgement_.judge(-50), Judgement::Perfect);
}

TEST_F(NormalJudgementTest, JudgesGreatWithin75Milliseconds)
{
    EXPECT_EQ(judgement_.judge(51), Judgement::Great);
    EXPECT_EQ(judgement_.judge(-51), Judgement::Great);
    EXPECT_EQ(judgement_.judge(75), Judgement::Great);
    EXPECT_EQ(judgement_.judge(-75), Judgement::Great);
}

TEST_F(NormalJudgementTest, JudgesGoodWithin100Milliseconds)
{
    EXPECT_EQ(judgement_.judge(76), Judgement::Good);
    EXPECT_EQ(judgement_.judge(-76), Judgement::Good);
    EXPECT_EQ(judgement_.judge(100), Judgement::Good);
    EXPECT_EQ(judgement_.judge(-100), Judgement::Good);
}

TEST_F(NormalJudgementTest, JudgesMissOutside100Milliseconds)
{
    EXPECT_EQ(judgement_.judge(101), Judgement::Miss);
    EXPECT_EQ(judgement_.judge(-101), Judgement::Miss);
    EXPECT_EQ(judgement_.judge(200), Judgement::Miss);
    EXPECT_EQ(judgement_.judge(-200), Judgement::Miss);
}

// StandardScoringPolicy tests

TEST(StandardScoringPolicyTest, ReturnsCorrectPoints)
{
    StandardScoringPolicy policy;

    EXPECT_EQ(policy.pointsFor(Judgement::Perfect), 1000);
    EXPECT_EQ(policy.pointsFor(Judgement::Great), 750);
    EXPECT_EQ(policy.pointsFor(Judgement::Good), 500);
    EXPECT_EQ(policy.pointsFor(Judgement::Miss), 0);
}

// NoteJudge tests

class NoteJudgeTest : public ::testing::Test {
protected:
    NoteJudgeTest() : judge_(std::make_shared<NormalJudgement>(), std::make_shared<StandardScoringPolicy>())
    {

    }

    NoteJudge judge_;
    Score score_;
    Combo combo_;
};

TEST_F(NoteJudgeTest, AwardsPerfectPointsAndIncrementsCombo)
{
    const auto result = judge_.resolve(1000, 1000, score_, combo_);

    EXPECT_EQ(result, Judgement::Perfect);
    EXPECT_EQ(score_.value(), 1000);
    EXPECT_EQ(combo_.value(), 1);
    EXPECT_EQ(combo_.maxValue(), 1);
}

TEST_F(NoteJudgeTest, HandlesEarlyAndLateInputs)
{
    EXPECT_EQ(judge_.resolve(1000, 950, score_, combo_), Judgement::Perfect);

    EXPECT_EQ(judge_.resolve(2000, 2075, score_, combo_), Judgement::Great);

    EXPECT_EQ(score_.value(), 1750);
    EXPECT_EQ(combo_.value(), 2);
}

TEST_F(NoteJudgeTest, AddsCorrectPointsForEachJudgement)
{
    EXPECT_EQ(judge_.resolveDifference(0, score_, combo_), Judgement::Perfect);

    EXPECT_EQ(judge_.resolveDifference(60, score_, combo_), Judgement::Great);

    EXPECT_EQ(judge_.resolveDifference(90, score_, combo_), Judgement::Good);

    EXPECT_EQ(score_.value(), 2250);
    EXPECT_EQ(combo_.value(), 3);
}

TEST_F(NoteJudgeTest, MissAddsNoPointsAndResetsCombo)
{
    judge_.resolveDifference(0, score_, combo_);
    judge_.resolveDifference(0, score_, combo_);

    ASSERT_EQ(combo_.value(), 2);

    EXPECT_EQ(judge_.resolveDifference(101, score_, combo_), Judgement::Miss);

    EXPECT_EQ(score_.value(), 2000);
    EXPECT_EQ(combo_.value(), 0);
    EXPECT_EQ(combo_.maxValue(), 2);
}

TEST_F(NoteJudgeTest, HandlesNegativeTimingDifference)
{
    EXPECT_EQ(judge_.resolveDifference(-75, score_, combo_), Judgement::Great);

    EXPECT_EQ(score_.value(), 750);
}

TEST_F(NoteJudgeTest, HandlesExtremeTimingDifferences)
{
    EXPECT_EQ(judge_.resolve(INT_MIN, 0, score_, combo_), Judgement::Miss);

    EXPECT_EQ(judge_.resolve(INT_MAX, 0, score_, combo_), Judgement::Miss);

    EXPECT_EQ(score_.value(), 0);
    EXPECT_EQ(combo_.value(), 0);
}

TEST(NoteJudgeValidationTest, RejectsNullJudgementPolicy)
{
    EXPECT_THROW(NoteJudge(nullptr, std::make_shared<StandardScoringPolicy>()), std::invalid_argument);
}

TEST(NoteJudgeValidationTest, RejectsNullScoringPolicy)
{
    EXPECT_THROW(NoteJudge(std::make_shared<NormalJudgement>(), nullptr), std::invalid_argument);
}

// Score tests

TEST(ScoreTest, IgnoresZeroAndNegativePoints)
{
    Score score;

    score.add(1000);
    score.add(0);
    score.add(-500);

    EXPECT_EQ(score.value(), 1000);
}

// Combo tests

TEST(ComboTest, TracksCurrentAndMaximumCombo)
{
    Combo combo;

    combo.registerHit();
    combo.registerHit();
    combo.registerHit();

    EXPECT_EQ(combo.value(), 3);
    EXPECT_EQ(combo.maxValue(), 3);

    combo.reset();

    EXPECT_EQ(combo.value(), 0);
    EXPECT_EQ(combo.maxValue(), 3);

    combo.registerHit();

    EXPECT_EQ(combo.value(), 1);
    EXPECT_EQ(combo.maxValue(), 3);
}

} // namespace
} // namespace rhythm