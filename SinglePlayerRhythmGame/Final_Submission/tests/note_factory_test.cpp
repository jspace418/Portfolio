#include "../core/song/StandardNoteFactory.h"
#include "../core/song/TapNote.h"
#include "../core/song/HoldNote.h"

#include <gtest/gtest.h>

namespace rhythm {
namespace {

TEST(NoteFactoryTest, CreatesTapNote)
{
    StandardNoteFactory factory;

    auto note = factory.createTapNote(1000, 2);

    ASSERT_NE(note, nullptr);
    EXPECT_EQ(note->type(), NoteType::Tap);
    EXPECT_EQ(note->timestampMs(), 1000);
    EXPECT_EQ(note->lane(), 2);
}

TEST(NoteFactoryTest, CreatesHoldNote)
{
    StandardNoteFactory factory;

    auto note = factory.createHoldNote(2000, 800, 1);

    ASSERT_NE(note, nullptr);
    EXPECT_EQ(note->type(), NoteType::Hold);
    EXPECT_EQ(note->timestampMs(), 2000);
    EXPECT_EQ(note->lane(), 1);

    const auto* hold = dynamic_cast<const HoldNote*>(note.get());

    ASSERT_NE(hold, nullptr);
    EXPECT_EQ(hold->durationMs(), 800);
    EXPECT_EQ(hold->endTimestampMs(), 2800);
}

TEST(NoteFactoryTest, RejectsInvalidTapNote)
{
    StandardNoteFactory factory;

    EXPECT_THROW(factory.createTapNote(-1, 0), std::invalid_argument);
}

TEST(NoteFactoryTest, RejectsInvalidHoldNote)
{
    StandardNoteFactory factory;

    EXPECT_THROW(factory.createHoldNote(1000, 0, 0), std::invalid_argument);
}

} // namespace
} // namespace rhythm