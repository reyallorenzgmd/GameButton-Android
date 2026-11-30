
#include <Geode/Geode.hpp>

#include "AndroidManager.hpp"
#include "SongManager.hpp"

using namespace geode::prelude;

namespace obsjukebox {
namespace android {

static bool initializeAndroidSystems() {
    auto& audioManager = getAndroidManager();

    if (!audioManager.initialize()) {
        log::error("OBSJukebox Android: Audio manager initialization failed!");
        return false;
    }

    // Initialize the song manager singleton.
    auto& songManager = getSongManager();
    (void)songManager;

    log::info("OBSJukebox Android: Systems initialized!");
    return true;
}

static void shutdownAndroidSystems() {
    getAndroidManager().shutdown();

    log::info("OBSJukebox Android: Systems shut down.");
}

} // namespace android
} // namespace obsjukebox

$on_mod(Loaded) {
    obsjukebox::android::initializeAndroidSystems();
}

$on_mod(Unloaded) {
    obsjukebox::android::shutdownAndroidSystems();
}
