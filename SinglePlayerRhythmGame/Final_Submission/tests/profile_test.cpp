#include "../core/progression/Profile.h"
#include "../core/progression/SongResult.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

namespace rhythm {
namespace {

// Profile construction

TEST(ProfileTest, CreatesProfileWithPlayerName)
{
    Profile profile("Player1");

    EXPECT_EQ(profile.playerName(), "Player1");
    EXPECT_EQ(profile.resultCount(), 0U);
    EXPECT_TRUE(profile.unlockedSongs().empty());
}

TEST(ProfileTest, RejectsEmptyPlayerName)
{
    EXPECT_THROW(Profile(""), std::invalid_argument);
}

// Song unlocking

TEST(ProfileTest, UnlocksSong)
{
    Profile profile("Player1");

    profile.unlockSong("song-1");

    EXPECT_TRUE(profile.isSongUnlocked("song-1"));
}

TEST(ProfileTest, DoesNotUnlockEmptySongId)
{
    Profile profile("Player1");

    profile.unlockSong("");

    EXPECT_TRUE(profile.unlockedSongs().empty());
    EXPECT_FALSE(profile.isSongUnlocked(""));
}

TEST(ProfileTest, DoesNotDuplicateUnlockedSongs)
{
    Profile profile("Player1");

    profile.unlockSong("song-1");
    profile.unlockSong("song-1");

    EXPECT_EQ(profile.unlockedSongs().size(), 1U);
}

// Adding and retrieving results

TEST(ProfileTest, AddsAndRetrievesResult)
{
    Profile profile("Player1");

    profile.addResult(SongResult("song-1", "Normal", 95000, 45, 97.5));

    ASSERT_EQ(profile.resultCount(), 1U);

    const SongResult* result = profile.bestResult("song-1", "Normal");

    ASSERT_NE(result, nullptr);

    EXPECT_EQ(result->songId(), "song-1");
    EXPECT_EQ(result->difficulty(), "Normal");
    EXPECT_EQ(result->score(), 95000);
    EXPECT_EQ(result->maxCombo(), 45);
    EXPECT_DOUBLE_EQ(result->accuracy(), 97.5);
}

TEST(ProfileTest, ReturnsNullptrForMissingResult)
{
    Profile profile("Player1");

    EXPECT_EQ(profile.bestResult("unknown-song", "Normal"), nullptr);
}

TEST(ProfileTest, StoresResultsForDifferentSongs)
{
    Profile profile("Player1");

    profile.addResult(SongResult("song-1", "Normal", 95000, 45, 97.5));

    profile.addResult(SongResult("song-2", "Normal", 80000, 30, 90.0));

    EXPECT_EQ(profile.resultCount(), 2U);

    EXPECT_NE(profile.bestResult("song-1", "Normal"), nullptr);
    EXPECT_NE(profile.bestResult("song-2", "Normal"), nullptr);
}

TEST(ProfileTest, StoresResultsForDifferentDifficulties)
{
    Profile profile("Player1");

    profile.addResult(SongResult("song-1", "Easy", 50000, 30, 85.0));

    profile.addResult(SongResult("song-1", "Normal", 95000, 45, 97.5));

    profile.addResult(SongResult("song-1", "Hard", 120000, 60, 99.0));

    EXPECT_EQ(profile.resultCount(), 3U);

    EXPECT_EQ(profile.bestResult("song-1", "Easy")->score(), 50000);

    EXPECT_EQ(profile.bestResult("song-1", "Normal")->score(), 95000);

    EXPECT_EQ(profile.bestResult("song-1", "Hard")->score(), 120000);
}

// Personal-best management

TEST(ProfileTest, ReplacesExistingResultWithHigherScore)
{
    Profile profile("Player1");

    profile.addResult(SongResult("song-1", "Normal", 90000, 40, 95.0));

    profile.addResult(SongResult("song-1", "Normal", 100000, 50, 98.0));

    ASSERT_EQ(profile.resultCount(), 1U);

    const SongResult* result = profile.bestResult("song-1", "Normal");

    ASSERT_NE(result, nullptr);

    EXPECT_EQ(result->score(), 100000);
    EXPECT_EQ(result->maxCombo(), 50);
    EXPECT_DOUBLE_EQ(result->accuracy(), 98.0);
}

TEST(ProfileTest, KeepsExistingResultWhenNewScoreIsLower)
{
    Profile profile("Player1");

    profile.addResult(SongResult("song-1", "Normal", 100000, 50, 98.0));

    profile.addResult(SongResult("song-1", "Normal", 90000, 40, 95.0));

    ASSERT_EQ(profile.resultCount(), 1U);

    const SongResult* result = profile.bestResult("song-1", "Normal");

    ASSERT_NE(result, nullptr);

    EXPECT_EQ(result->score(), 100000);
    EXPECT_EQ(result->maxCombo(), 50);
    EXPECT_DOUBLE_EQ(result->accuracy(), 98.0);
}

TEST(ProfileTest, KeepsExistingResultWhenNewScoreIsEqual)
{
    Profile profile("Player1");

    profile.addResult(SongResult("song-1", "Normal", 100000, 50, 98.0));

    profile.addResult(SongResult("song-1", "Normal", 100000, 60, 99.0));

    ASSERT_EQ(profile.resultCount(), 1U);

    const SongResult* result = profile.bestResult("song-1", "Normal");

    ASSERT_NE(result, nullptr);

    // Equal scores do not replace the existing result.
    EXPECT_EQ(result->maxCombo(), 50);
    EXPECT_DOUBLE_EQ(result->accuracy(), 98.0);
}

// SongResult validation

TEST(SongResultTest, RejectsEmptySongId)
{
    EXPECT_THROW(SongResult("", "Normal", 1000, 10, 90.0), std::invalid_argument);
}

TEST(SongResultTest, RejectsEmptyDifficulty)
{
    EXPECT_THROW(SongResult("song-1", "", 1000, 10, 90.0), std::invalid_argument);
}

TEST(SongResultTest, RejectsNegativeScore)
{
    EXPECT_THROW(SongResult("song-1", "Normal", -1, 10, 90.0), std::invalid_argument);
}

TEST(SongResultTest, RejectsNegativeCombo)
{
    EXPECT_THROW(SongResult("song-1", "Normal", 1000, -1, 90.0), std::invalid_argument);
}

TEST(SongResultTest, RejectsAccuracyOutsideValidRange)
{
    EXPECT_THROW(SongResult("song-1", "Normal", 1000, 10, -0.1), std::invalid_argument);

    EXPECT_THROW(SongResult("song-1", "Normal", 1000, 10, 100.1), std::invalid_argument);
}

TEST(SongResultTest, AcceptsAccuracyAtRangeBoundaries)
{
    EXPECT_NO_THROW(SongResult("song-1", "Normal", 1000, 10, 0.0));

    EXPECT_NO_THROW(SongResult("song-1", "Normal", 1000, 10, 100.0));
}

} // namespace
} // namespace