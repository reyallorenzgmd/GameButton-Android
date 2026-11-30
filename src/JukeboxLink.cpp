
#include "JukeboxLink.hpp"

#include <Geode/Geode.hpp>
#include <jukebox/managers/nong_manager.hpp>

using namespace geode::prelude;

namespace separate_song::jukebox_link {

namespace {

bool initialized = false;

}

bool initialize() {
    auto jukeboxMod =
        Loader::get()->getLoadedMod("fleym.nongd");

    if (!jukeboxMod) {
        log::warn(
            "OBSJukebox Android: Jukebox is not loaded."
        );
        return false;
    }

    auto& manager = jukebox::NongManager::get();

    if (!manager.initialized()) {
        log::warn(
            "OBSJukebox Android: Jukebox is not initialized."
        );
        return false;
    }

    initialized = true;

    log::info(
        "OBSJukebox Android: Connected to Jukebox!"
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
        jukebox::NongManager::get().initialized();
}

std::optional<SongInfo> getActiveSong(int songID) {
    if (!isAvailable())
        return std::nullopt;

    auto& manager = jukebox::NongManager::get();

    auto nongs = manager.getNongs(songID);

    if (!nongs || !*nongs)
        return std::nullopt;

    auto* collection = *nongs;

    auto* active = collection->active();

    if (!active)
        return std::nullopt;

    auto* metadata = active->metadata();

    if (!metadata)
        return std::nullopt;

    SongInfo result;

    result.songID = metadata->gdID;
    result.uniqueID = metadata->uniqueID;
    result.name = metadata->name;
    result.artist = metadata->artist;
    result.startOffset = metadata->startOffset;
    result.isDefault = collection->isDefaultActive();

    if (auto path = active->path()) {
        result.path = path->string();
    }

    return result;
}

}
