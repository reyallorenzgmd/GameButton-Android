#include "JukeboxLink.hpp"

#include <Geode/Geode.hpp>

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

        initialized = false;
        return false;
    }

    initialized = true;

    log::info(
        "OBSJukebox Android: Jukebox mod detected!"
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

    return Loader::get()->getLoadedMod("fleym.nongd") != nullptr;
}

std::optional<SongInfo> getActiveSong(int songID) {
    if (!isAvailable())
        return std::nullopt;

    // Active-song retrieval will be implemented
    // through a supported Jukebox integration API.

    return std::nullopt;
}

}
