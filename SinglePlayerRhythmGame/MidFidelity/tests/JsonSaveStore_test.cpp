#include "../core/infrastructure/JsonSaveStore.h"

#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>

#include <cassert>
#include <iostream>

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);

    QTemporaryDir temporaryDirectory;
    assert(temporaryDirectory.isValid());

    rhythm::JsonSaveStore store(temporaryDirectory.path());

    rhythm::Profile profile("Player1");

    profile.unlockSong("song-1");
    profile.unlockSong("song-2");

    profile.addResult(rhythm::SongResult("song-1", 95000, 45, 97.5));

    store.save(profile);

    const auto loaded = store.load("Player1");

    assert(loaded.has_value());
    assert(loaded->playerName() == "Player1");
    assert(loaded->isSongUnlocked("song-1"));
    assert(loaded->isSongUnlocked("song-2"));
    assert(loaded->resultCount() == 1);

    const auto& result = loaded->results().front();

    assert(result.songId() == "song-1");
    assert(result.score() == 95000);
    assert(result.maxCombo() == 45);
    assert(result.accuracy() == 97.5);

    assert(!store.load("UnknownPlayer").has_value());
    
    std::cout << "JsonSaveStore Test Passed";
    return 0;
}