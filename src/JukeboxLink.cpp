
#include "JukeboxLink.hpp"

#include <Geode/Geode.hpp>
#include <asp/fs/std.hpp>

using namespace geode::prelude;

namespace separate_song::jukebox_link {

namespace {

bool initialized = false;

matjson::Value getOBSSelections() {
    return Mod::get()->getSavedValue<matjson::Value>(
        "obs-selections",
        matjson::Value::object()
    );
}

matjson::Value findManifestSong(
    matjson::Value const& manifest,
    std::string const& uid,
    bool original
) {
    if (
        original ||
        manifest["default"]["unique_id"].asString().unwrapOr("") == uid
    ) {
        return manifest["default"];
    }

    for (char const* group : {"locals", "hosted", "youtube"}) {
        if (!manifest[group].isArray())
            continue;

        for (auto const& song : manifest[group].asArray().unwrap()) {
            if (
                song["unique_id"].asString().unwrapOr("") == uid
            ) {
                return song;
            }
        }
    }

    return {};
}

std::string getOriginalSongPath(int songID) {
    if (songID < 0) {
        auto name = LevelTools::getAudioFileName(-songID - 1);

        return CCFileUtils::get()->fullPathForFilename(
            name.c_str(),
            false
        );
    }

    auto folderString =
        MusicDownloadManager::sharedState()->pathForSongFolder(songID);

    if (folderString.empty())
        return {};

    asp::fs::Path folder(folderString);

    auto filename =
        std::to_string(songID) +
        (songID > 9999999 ? ".ogg" : ".mp3");

    auto path = (folder / filename).string();

    return CCFileUtils::get()->fullPathForFilename(
        path.c_str(),
        false
    );
}

} // namespace

bool initialize() {
    auto jukeboxMod =
        Loader::get()->getLoadedMod("fleym.nongd");

    if (!jukeboxMod) {
        initialized = false;

        log::warn(
            "OBSJukebox Android: Jukebox is not loaded."
        );

        return false;
    }

    if (
        jukeboxMod->getVersion().toNonVString()
        != JUKEBOX_VERSION
    ) {
        initialized = false;

        log::warn(
            "OBSJukebox Android: Unsupported Jukebox version."
        );

        return false;
    }

    initialized = true;

    log::info(
        "OBSJukebox Android: Jukebox connection initialized!"
    );

    return true;
}

void shutdown() {
    initialized = false;

    log::info(
        "OBSJukebox Android: Jukebox connection stopped."
    );
}

bool isAvailable() {
    if (!initialized)
        return false;

    auto jukeboxMod =
        Loader::get()->getLoadedMod("fleym.nongd");

    return jukeboxMod &&
        jukeboxMod->getVersion().toNonVString()
        == JUKEBOX_VERSION;
}

std::optional<SongInfo> getActiveSong(int songID) {
    if (!isAvailable())
        return std::nullopt;

    auto selections = getOBSSelections();
    auto key = std::to_string(songID);

    if (!selections.contains(key))
        return std::nullopt;

    auto const& selected = selections[key];

    SongInfo info;

    info.songID = songID;
    info.uniqueID =
        selected["uid"].asString().unwrapOr("");

    if (info.uniqueID.empty())
        return std::nullopt;

    info.name =
        selected["name"].asString().unwrapOr("OBS song");

    info.path =
        selected["path"].asString().unwrapOr("");

    info.startOffset =
        static_cast<float>(
            selected["offset"].asInt().unwrapOr(0)
        ) / 1000.0f;

    info.isDefault =
        selected["original"].asBool().unwrapOr(false);

    auto jukeboxMod =
        Loader::get()->getLoadedMod("fleym.nongd");

    if (!jukeboxMod)
        return std::nullopt;

    auto saveDir = jukeboxMod->getSaveDir();

    auto manifestPath =
        saveDir / "manifest" /
        (key + ".json");

    auto result = file::readJson(manifestPath);

    if (result && result.unwrap().isObject()) {
        auto manifest = result.unwrap();

        auto metadata = findManifestSong(
            manifest,
            info.uniqueID,
            info.isDefault
        );

        if (metadata.isObject()) {
            info.name =
                metadata["name"].asString().unwrapOr(info.name);

            info.artist =
                metadata["artist"].asString().unwrapOr("");

            auto offset =
                metadata["offset"].asInt();

            if (offset) {
                info.startOffset =
                    static_cast<float>(offset.unwrap()) / 1000.0f;
            }

            auto filename =
                metadata["filename"].asString().unwrapOr("");

            auto storedPath =
                metadata["path"].asString().unwrapOr("");

            if (!info.isDefault && !filename.empty()) {
                info.path =
                    (saveDir / "nongs" / filename).string();
            }
            else if (!storedPath.empty()) {
                info.path = storedPath;
            }
            else if (!filename.empty()) {
                info.path =
                    (saveDir / "nongs" / filename).string();
            }
        }
    }

    if (info.isDefault && info.path.empty()) {
        info.path = getOriginalSongPath(songID);
    }

    log::info(
        "OBSJukebox Android: Resolved OBS selection: {}",
        info.name
    );

    return info;
}

} // namespace separate_song::jukebox_link
