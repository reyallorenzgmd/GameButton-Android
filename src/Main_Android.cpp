
#include <Geode/Geode.hpp>

#include "AndroidManager.hpp"
#include "SongManager.hpp"
#include "JukeboxLink.hpp"

using namespace geode::prelude;

namespace obsjukebox {
namespace android {

static bool initializeAndroidSystems() {
    auto& audioManager = getAndroidManager();

    if (!audioManager.initialize()) {
        log::error(
            "OBSJukebox Android: Audio manager initialization failed!"
        );
        return false;
    }

    // Initialize the song manager.
    auto& songManager = getSongManager();
    (void)songManager;

    // Initialize the Jukebox connection.
    if (!separate_song::jukebox_link::initialize()) {
        log::warn(
            "OBSJukebox Android: Jukebox connection is unavailable."
        );
    }

    log::info(
        "OBSJukebox Android: Systems initialized!"
    );

    return true;
}

static void shutdownAndroidSystems() {
    separate_song::jukebox_link::shutdown();
    getAndroidManager().shutdown();

    log::info(
        "OBSJukebox Android: Systems shut down."
    );
}

} // namespace android
} // namespace obsjukebox

$on_mod(Loaded) {
    obsjukebox::android::initializeAndroidSystems();
}
