#include "../core/gameplay/GameSession.h"
#include "../core/gameplay/NormalJudgement.h"
#include "../core/gameplay/StandardScoringPolicy.h"
#include "../core/song/TapNote.h"

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

namespace rhythm {
namespace {

// Creates a NoteJudge using the real judgement and scoring policies.
NoteJudge createNoteJudge()
{
    auto judgement = std::make_shared<NormalJudgement>();
    auto scoring = std::make_shared<StandardScoringPolicy>();

    return NoteJudge(judgement, scoring);
}

// Creates a song containing one tap note at 1000 ms in lane 0.
std::shared_ptr<const Song> createTestSong()
{
    auto chart = std::make_shared<Chart>("Normal");

    chart->addNote(std::make_unique<TapNote>(1000, 0));

    return std::make_shared<Song>("test-song", "Test Song", chart);
}

GameSession createTestSession()
{
    return GameSession(createTestSong(), createNoteJudge());
}

// --------------------------------------------------
// DP3: Lifecycle tests
// --------------------------------------------------

TEST(GameSessionLifecycleTest, InitialStateIsPreparing)
{
    auto session = createTestSession();

    EXPECT_EQ(session.status(), SessionStatus::Preparing);
}

TEST(GameSessionLifecycleTest, CanStartFromPreparing)
{
    auto session = createTestSession();

    EXPECT_TRUE(session.start());
    EXPECT_EQ(session.status(), SessionStatus::Playing);
}

TEST(GameSessionLifecycleTest, CannotPauseBeforeStarting)
{
    auto session = createTestSession();

    EXPECT_FALSE(session.pause());
    EXPECT_EQ(session.status(), SessionStatus::Preparing);
}

TEST(GameSessionLifecycleTest, CannotResumeBeforeStarting)
{
    auto session = createTestSession();

    EXPECT_FALSE(session.resume());
    EXPECT_EQ(session.status(), SessionStatus::Preparing);
}

TEST(GameSessionLifecycleTest, CannotFinishBeforeStarting)
{
    auto session = createTestSession();

    EXPECT_FALSE(session.finish());
    EXPECT_EQ(session.status(), SessionStatus::Preparing);
}

TEST(GameSessionLifecycleTest, CannotStartTwice)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());

    EXPECT_FALSE(session.start());
    EXPECT_EQ(session.status(), SessionStatus::Playing);
}

TEST(GameSessionLifecycleTest, CannotResumeWhilePlaying)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());

    EXPECT_FALSE(session.resume());
    EXPECT_EQ(session.status(), SessionStatus::Playing);
}

TEST(GameSessionLifecycleTest, CanPauseWhilePlaying)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());

    EXPECT_TRUE(session.pause());
    EXPECT_EQ(session.status(), SessionStatus::Paused);
}

TEST(GameSessionLifecycleTest, CannotPauseTwice)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());
    ASSERT_TRUE(session.pause());

    EXPECT_FALSE(session.pause());
    EXPECT_EQ(session.status(), SessionStatus::Paused);
}

TEST(GameSessionLifecycleTest, CanResumeAfterPausing)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());
    ASSERT_TRUE(session.pause());

    EXPECT_TRUE(session.resume());
    EXPECT_EQ(session.status(), SessionStatus::Playing);
}

TEST(GameSessionLifecycleTest, CannotResumeTwice)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());
    ASSERT_TRUE(session.pause());
    ASSERT_TRUE(session.resume());

    EXPECT_FALSE(session.resume());
    EXPECT_EQ(session.status(), SessionStatus::Playing);
}

TEST(GameSessionLifecycleTest, CanFinishWhilePlaying)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());

    EXPECT_TRUE(session.finish());
    EXPECT_EQ(session.status(), SessionStatus::Finished);
}

TEST(GameSessionLifecycleTest, CanFinishWhilePaused)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());
    ASSERT_TRUE(session.pause());

    EXPECT_TRUE(session.finish());
    EXPECT_EQ(session.status(), SessionStatus::Finished);
}

TEST(GameSessionLifecycleTest, CannotTransitionOutOfFinished)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());
    ASSERT_TRUE(session.finish());

    EXPECT_FALSE(session.start());
    EXPECT_FALSE(session.pause());
    EXPECT_FALSE(session.resume());
    EXPECT_FALSE(session.finish());

    EXPECT_EQ(session.status(), SessionStatus::Finished);
}

// --------------------------------------------------
// DP9: Failure-scenario tests
// --------------------------------------------------

TEST(GameSessionFailureTest, RejectsNullSong)
{
    EXPECT_THROW(GameSession(nullptr, createNoteJudge()), std::invalid_argument);
}

TEST(GameSessionFailureTest, RejectsNegativePlaybackTime)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());

    EXPECT_FALSE(session.update(-1));
    EXPECT_EQ(session.status(), SessionStatus::Playing);
}

TEST(GameSessionFailureTest, RejectsBackwardPlaybackTime)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());

    ASSERT_TRUE(session.update(500));

    EXPECT_FALSE(session.update(400));
    EXPECT_EQ(session.status(), SessionStatus::Playing);
}

TEST(GameSessionFailureTest, RejectsInputWhilePreparing)
{
    auto session = createTestSession();

    PlayerInput input(1000, 0, InputAction::Press);

    EXPECT_FALSE(session.submitInput(input).has_value());
}

TEST(GameSessionFailureTest, RejectsInputWhilePaused)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());
    ASSERT_TRUE(session.pause());

    PlayerInput input(1000, 0, InputAction::Press);

    EXPECT_FALSE(session.submitInput(input).has_value());
    EXPECT_EQ(session.status(), SessionStatus::Paused);
}

TEST(GameSessionFailureTest, RejectsInputEarlierThanLastUpdate)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());
    ASSERT_TRUE(session.update(500));

    PlayerInput input(400, 0, InputAction::Press);

    EXPECT_FALSE(session.submitInput(input).has_value());
}

TEST(GameSessionFailureTest, RejectsNegativeInputTimestamp)
{
    EXPECT_THROW(PlayerInput(-1, 0, InputAction::Press), std::invalid_argument);
}

TEST(GameSessionFailureTest, AutomaticallyMissesUnhitNote)
{
    auto session = createTestSession();

    ASSERT_TRUE(session.start());

    // The note is at 1000 ms. Updating beyond its 100 ms
    // late window should register a Miss.
    ASSERT_TRUE(session.update(1101));

    EXPECT_EQ(session.judgedNoteCount(), 1u);
    EXPECT_EQ(session.remainingNoteCount(), 0u);
    EXPECT_EQ(session.judgementCount(Judgement::Miss), 1u);
    EXPECT_EQ(session.status(), SessionStatus::Finished);
}

} // namespace
} // namespace rhythm