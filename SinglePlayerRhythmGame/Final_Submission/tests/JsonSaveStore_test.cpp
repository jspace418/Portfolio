#include "../core/infrastructure/JsonSaveStore.h"
#include "../core/progression/Profile.h"
#include "../core/progression/SongResult.h"

#include <QCoreApplication>
#include <QTemporaryDir>

#include <memory>

#include <gtest/gtest.h>

namespace {

class JsonSaveStoreTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        ASSERT_TRUE(temporaryDirectory_.isValid());

        store_ = std::make_unique<rhythm::JsonSaveStore>(temporaryDirectory_.path());
    }

    QTemporaryDir temporaryDirectory_;
    std::unique_ptr<rhythm::JsonSaveStore> store_;
};

TEST_F(JsonSaveStoreTest, SavesAndLoadsProfile)
{
    rhythm::Profile profile("Player1");

    profile.unlockSong("song-1");
    profile.unlockSong("song-2");

    profile.addResult(rhythm::SongResult("song-1", "Normal", 95000, 45, 97.5));

    store_->save(profile);

    const auto loaded = store_->load("Player1");

    ASSERT_TRUE(loaded.has_value());

    EXPECT_EQ(loaded->playerName(), "Player1");
    EXPECT_TRUE(loaded->isSongUnlocked("song-1"));
    EXPECT_TRUE(loaded->isSongUnlocked("song-2"));
    EXPECT_EQ(loaded->resultCount(), 1U);

    const auto* result = loaded->bestResult("song-1", "Normal");

    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->songId(), "song-1");
    EXPECT_EQ(result->difficulty(), "Normal");
    EXPECT_EQ(result->score(), 95000);
    EXPECT_EQ(result->maxCombo(), 45);
    EXPECT_DOUBLE_EQ(result->accuracy(), 97.5);
}

TEST_F(JsonSaveStoreTest, PreservesResultsForDifferentDifficulties)
{
    rhythm::Profile profile("Player1");

    profile.addResult(rhythm::SongResult("song-1", "Easy", 50000, 30, 85.0));

    profile.addResult(rhythm::SongResult("song-1", "Normal", 95000, 45, 97.5));

    profile.addResult(rhythm::SongResult("song-1", "Hard", 120000, 60, 99.0));

    store_->save(profile);

    const auto loaded = store_->load("Player1");

    ASSERT_TRUE(loaded.has_value());
    ASSERT_EQ(loaded->resultCount(), 3U);

    EXPECT_EQ(loaded->bestResult("song-1", "Easy")->score(), 50000);
    EXPECT_EQ(loaded->bestResult("song-1", "Normal")->score(), 95000);
    EXPECT_EQ(loaded->bestResult("song-1", "Hard")->score(), 120000);
}

TEST_F(JsonSaveStoreTest, ReturnsNoProfileForUnknownPlayer)
{
    EXPECT_FALSE(store_->load("UnknownPlayer").has_value());
}

TEST_F(JsonSaveStoreTest, KeepsOnlyBestResultForEachDifficulty)
{
    rhythm::Profile profile("Player1");

    profile.addResult(rhythm::SongResult("song-1", "Normal", 90000, 40, 95.0));

    // Lower score must not replace the existing result.
    profile.addResult(rhythm::SongResult("song-1", "Normal", 80000, 35, 90.0));

    // Higher score must replace the existing result.
    profile.addResult(rhythm::SongResult("song-1", "Normal", 100000, 50, 98.0));

    store_->save(profile);

    const auto loaded = store_->load("Player1");

    ASSERT_TRUE(loaded.has_value());
    ASSERT_EQ(loaded->resultCount(), 1U);

    const auto* result = loaded->bestResult("song-1", "Normal");

    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->score(), 100000);
    EXPECT_EQ(result->maxCombo(), 50);
    EXPECT_DOUBLE_EQ(result->accuracy(), 98.0);
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}