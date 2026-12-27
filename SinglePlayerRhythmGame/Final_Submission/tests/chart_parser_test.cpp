#include "../core/song/ChartParser.h"
#include "../core/song/HoldNote.h"

#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <memory>

namespace {

bool parseFails(const std::string& text, const std::string& expectedMessage)
{
    std::istringstream input(text);

    try {
        (void)rhythm::ChartParser{}.parse(input, "test.chart");
    }
    catch(const rhythm::ChartParseError& error) {
        return std::string(error.what()).find(expectedMessage) != std::string::npos;
    }

    return false;
}

const std::string validHeader =
    "RHYTHM_CHART 1\n"
    "difficulty=Easy\n"
    "lanes=4\n"
    "offset_ms=0\n";

} // namespace

TEST(ChartParserTest, ParsesValidChartWithTapAndHoldNotes)
{
    const std::string chartText =
        "RHYTHM_CHART 1\n"
        "difficulty=Easy\n"
        "lanes=4\n"
        "offset_ms=-25\n"
        "\n"
        "# Notes start here\n"
        "tap,0,1000,0\n"
        "hold,2,2000,800\n";

    std::istringstream input(chartText);

    const rhythm::Chart chart = rhythm::ChartParser{}.parse(input, "valid.chart");

    ASSERT_EQ(chart.noteCount(), 2U);

    EXPECT_EQ(chart.difficulty(), "Easy");
    EXPECT_EQ(chart.offsetMs(), -25);

    EXPECT_EQ(chart.notes()[0]->type(), rhythm::NoteType::Tap);
    EXPECT_EQ(chart.notes()[0]->timestampMs(), 1000);
    EXPECT_EQ(chart.notes()[0]->lane(), 0);

    EXPECT_EQ(chart.notes()[1]->type(), rhythm::NoteType::Hold);
    EXPECT_EQ(chart.notes()[1]->timestampMs(), 2000);
    EXPECT_EQ(chart.notes()[1]->lane(), 2);

    const auto* hold = dynamic_cast<const rhythm::HoldNote*>(chart.notes()[1].get());

    ASSERT_NE(hold, nullptr);
    EXPECT_EQ(hold->durationMs(), 800);
    EXPECT_EQ(hold->endTimestampMs(), 2800);
}

TEST(ChartParserTest, RejectsInvalidLane)
{
    EXPECT_TRUE(parseFails(validHeader + "tap,4,1000,0\n", "lane must be between 0 and 3"));
}

TEST(ChartParserTest, RejectsNotesOutOfChronologicalOrder)
{
    EXPECT_TRUE(parseFails(validHeader + "tap,0,2000,0\ntap,1,1000,0\n", "ordered by nondecreasing time_ms"));
}

TEST(ChartParserTest, RejectsHoldWithZeroDuration)
{
    EXPECT_TRUE(parseFails(validHeader + "hold,0,1000,0\n", "hold note duration_ms must be positive"));
}

TEST(ChartParserTest, RejectsTapWithNonzeroDuration)
{
    EXPECT_TRUE(parseFails(validHeader + "tap,0,1000,200\n", "tap note duration_ms must be 0"));
}

TEST(ChartParserTest, RejectsUnsupportedLaneCount)
{
    EXPECT_TRUE(parseFails(
        "RHYTHM_CHART 1\n"
        "difficulty=Easy\n"
        "lanes=5\n"
        "offset_ms=0\n"
        "tap,0,1000,0\n",
        "requires exactly 4 lanes"
    ));
}

TEST(ChartParserTest, RejectsUnsupportedChartVersion)
{
    EXPECT_TRUE(parseFails(
        "RHYTHM_CHART 2\n"
        "difficulty=Easy\n"
        "lanes=4\n"
        "offset_ms=0\n"
        "tap,0,1000,0\n",
        "expected header"
    ));
}

TEST(ChartParserTest, RejectsMalformedNoteRow)
{
    EXPECT_TRUE(parseFails(validHeader + "tap,0,1000\n", "exactly 4 comma-separated fields"));
}