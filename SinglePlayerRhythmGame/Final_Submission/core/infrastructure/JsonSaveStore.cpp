#include "JsonSaveStore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>

#include <stdexcept>
#include <utility>
#include <cmath>
#include <limits>


namespace rhythm {

JsonSaveStore::JsonSaveStore(QString directory) : directory_(std::move(directory))
{
    if(directory_.isEmpty()) {
        throw std::invalid_argument("Save directory can't be empty");
    }
}

QString JsonSaveStore::filePathFor(const std::string& playerName) const
{
    const QByteArray nameBytes = QByteArray::fromStdString(playerName);

    // Encrypt using Sha256 hash
    const QByteArray hash = QCryptographicHash::hash(nameBytes, QCryptographicHash::Sha256).toHex();

    return QDir(directory_).filePath(QString::fromLatin1(hash) + ".json");
}

void JsonSaveStore::save(const Profile& profile)
{
    QDir directory(directory_);

    if(!directory.exists() && !directory.mkpath(".")) {
        throw std::runtime_error("Could not create the save directory");
    }

    // Save player name
    QJsonObject root;
    root["version"] = 1;
    root["playerName"] = QString::fromStdString(profile.playerName());

    // Save unlocked songs
    QJsonArray unlockedSongs;
    for(const std::string& songId : profile.unlockedSongs()) {
        unlockedSongs.append(QString::fromStdString(songId));
    }
    root["unlockedSongs"] = unlockedSongs;

    // Save song results
    QJsonArray results;
    for(const SongResult& result : profile.results()) {
        QJsonObject resultObject;

        resultObject["songId"] = QString::fromStdString(result.songId());
        resultObject["difficulty"] = QString::fromStdString(result.difficulty());

        resultObject["score"] = result.score();
        resultObject["maxCombo"] = result.maxCombo();
        resultObject["accuracy"] = result.accuracy();

        results.append(resultObject);
    }
    root["results"] = results;


    const QJsonDocument document(root);
    QSaveFile file(filePathFor(profile.playerName()));

    if(!file.open(QIODevice::WriteOnly)) {
        throw std::runtime_error("Could not open the save file for writing.");
    }

    if(file.write(document.toJson()) == -1) {
        file.cancelWriting();

        throw std::runtime_error("Could not write the save file.");
    }

    if(!file.commit()) {
        throw std::runtime_error("Could not commit the save file.");
    }
}

std::optional<Profile> JsonSaveStore::load(const std::string& playerName) const
{
    if(playerName.empty()) {
        throw std::invalid_argument(
            "Player name cannot be empty.");
    }

    QFile file(filePathFor(playerName));

    if(!file.exists()) {
        return std::nullopt;
    }

    if(!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(
            "Could not open the save file.");
    }

    QJsonParseError parseError;

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);

    if(parseError.error != QJsonParseError::NoError ||
        !document.isObject()) {
        throw std::runtime_error("Save file contains invalid JSON.");
    }

    const QJsonObject root = document.object();

    if(root.value("version").toInt(-1) != 1) {
        throw std::runtime_error("Save file has an unsupported format version");
    }

    const QString storedName = root.value("playerName").toString();

    if(storedName != QString::fromStdString(playerName)) {
        throw std::runtime_error("Save file contains an unexpected player name.");
    }

    if(!root.value("unlockedSongs").isArray() || !root.value("results").isArray()) {
        throw std::runtime_error("Save file is missing required profile data.");
    }

    Profile profile(playerName);

    const QJsonArray unlockedSongs = root.value("unlockedSongs").toArray();

    for(const QJsonValue& value : unlockedSongs) {
        if(!value.isString()) {
            throw std::runtime_error("Save file contains an invalid unlocked song.");
        }

        profile.unlockSong(value.toString().toStdString());
    }

    const QJsonArray results = root.value("results").toArray();

    for(const QJsonValue& value : results) {
        const QJsonObject resultObject = value.toObject();

        const QJsonValue songIdValue = resultObject.value("songId");
        const QJsonValue difficultyValue = resultObject.value("difficulty");
        const QJsonValue scoreValue = resultObject.value("score");
        const QJsonValue comboValue = resultObject.value("maxCombo");
        const QJsonValue accuracyValue = resultObject.value("accuracy");

        if(!songIdValue.isString() || !difficultyValue.isString() || !scoreValue.isDouble() || !comboValue.isDouble() || !accuracyValue.isDouble()) {
            throw std::runtime_error("Save file contains incomplete song result data.");
        }

        const double score = scoreValue.toDouble();
        const double maxCombo = comboValue.toDouble();
        const double accuracy = accuracyValue.toDouble();

        if(score < 0 || maxCombo < 0 || accuracy < 0.0 || accuracy > 100.0 || std::floor(score) != score || std::floor(maxCombo) != maxCombo || score > std::numeric_limits<int>::max() || maxCombo > std::numeric_limits<int>::max()) {
            throw std::runtime_error("Save file contains invalid song result values.");
        }

        profile.addResult(SongResult(
            resultObject.value("songId").toString().toStdString(),
            resultObject.value("difficulty").toString().toStdString(),
            static_cast<int>(score),
            static_cast<int>(maxCombo),
            accuracy
        ));
    }

    return profile;
}

} // namespace rhythm