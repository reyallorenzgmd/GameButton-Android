
#include "JukeboxLink.hpp"

#include <Geode/Geode.hpp>

#include <jukebox/managers/nong_manager.hpp>
#include <jukebox/nong/nong.hpp>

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

}

bool initialize() {
    auto jukeboxMod =
        Loader::get()->getLoadedMod("fleym.nongd");

    if (!jukeboxMod) {
        initialized = false;
        log::warn("OBSJukebox Android: Jukebox is not loaded.");
        return false;
    }

    if (
        jukeboxMod->getVersion().toNonVString()
        != JUKEBOX_VERSION
    ) {
        initialized = false;
        log::warn("OBSJukebox Android: Unsupported Jukebox version.");
        return false;
    }

    initialized = true;
    log::info("OBSJukebox Android: Jukebox connection initialized!");

    return true;
}

void shutdown() {
    initialized = false;
    log::info("OBSJukebox Android: Jukebox connection stopped.");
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

    if (!selections.contains(key)) {
        log::warn(
            "OBSJukebox Android: No saved OBS selection for song ID {}.",
            songID
        );
        return std::nullopt;
    }

    auto const& selected = selections[key];

    auto uid = selected["uid"].asString().unwrapOr("");

    if (uid.empty()) {
        log::error("OBSJukebox Android: Saved OBS selection has no UID.");
        return std::nullopt;
    }

    auto nongsResult =
        jukebox::NongManager::get().getNongs(songID);

    if (!nongsResult.has_value()) {
        log::warn(
            "OBSJukebox Android: No Jukebox NONG collection for ID {}.",
            songID
        );
        return std::nullopt;
    }

    auto songResult = nongsResult.value()->findSong(uid);

    if (!songResult.has_value()) {
        log::warn(
            "OBSJukebox Android: Could not find OBS song UID {}.",
            uid
        );
        return std::nullopt;
    }

    auto* song = songResult.value();

    if (!song)
        return std::nullopt;

    auto path = song->path();

    if (!path.has_value()) {
        log::warn(
            "OBSJukebox Android: OBS song is not downloaded: {}",
            uid
        );
        return std::nullopt;
    }

    SongInfo info;

    info.songID = songID;
    info.uniqueID = uid;
    info.path = path->string();

    auto* metadata = song->metadata();

    if (metadata) {
        info.name = metadata->name;
        info.artist = metadata->artist;
        info.startOffset =
            static_cast<float>(metadata->startOffset) / 1000.0f;
    }

    info.isDefault =
        selected["original"].asBool().unwrapOr(false);

    log::info(
        "OBSJukebox Android: Resolved OBS song: {}",
        info.name
    );

    log::info(
        "OBSJukebox Android: Resolved OBS path: {}",
        info.path
    );

    return info;
}

} // namespace separate_song::jukebox_link
