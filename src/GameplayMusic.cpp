
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "AndroidManager.hpp"
#include "MusicPlayback.hpp"
#include "JukeboxLink.hpp"

using namespace geode::prelude;

namespace {

bool obsPlaybackRequested = false;
bool obsPlaybackAttempted = false;

bool startOBSPlayback(PlayLayer* layer) {
    if (!layer || !layer->m_level)
        return false;

    auto& manager =
        obsjukebox::android::getAndroidManager();

    // Match Jukebox's song ID calculation.
    int songID = layer->m_level->m_songID > 0
        ? layer->m_level->m_songID
        : -layer->m_level->m_audioTrack - 1;

    log::info(
        "OBSJukebox Android: Looking up OBS selection for song ID {}.",
        songID
    );

    auto selected =
        separate_song::jukebox_link::getActiveSong(songID);

    if (!selected) {
        log::warn(
            "OBSJukebox Android: No OBS selection for song ID {}.",
            songID
        );
        return false;
    }

    if (selected->path.empty()) {
        log::error(
            "OBSJukebox Android: Selected song has no valid file path."
        );
        return false;
    }

    log::info(
        "OBSJukebox Android: Starting OBS song: {}",
        selected->name
    );

    if (!separate_song::music_playback::play(
        selected->path,
        manager.getMusicVolume()
    )) {
        log::error(
            "OBSJukebox Android: Could not start selected OBS song."
        );
        return false;
    }

    log::info(
        "OBSJukebox Android: OBS playback requested successfully."
    );

    return true;
}

void updateOBSPlayback(PlayLayer* layer) {
    auto& manager =
        obsjukebox::android::getAndroidManager();

    bool obsMode =
        manager.getMode() ==
        obsjukebox::android::AudioMode::OBS;

    if (!obsMode) {
        if (obsPlaybackAttempted) {
            separate_song::music_playback::stop();

            log::info(
                "OBSJukebox Android: Returning to Game music."
            );
        }

        obsPlaybackRequested = false;
        obsPlaybackAttempted = false;
        return;
    }

    // Only attempt the lookup once per OBS-mode activation.
    if (!obsPlaybackAttempted) {
        obsPlaybackAttempted = true;
        obsPlaybackRequested = startOBSPlayback(layer);
    }

    separate_song::music_playback::setVolume(
        manager.getMusicVolume()
    );

    separate_song::music_playback::update();
}

} // namespace

class $modify(OBSGameplayMusic, PlayLayer) {

    void startMusic() {
        PlayLayer::startMusic();

        obsPlaybackRequested = false;
        obsPlaybackAttempted = false;

        updateOBSPlayback(this);
    }

    void update(float dt) {
        PlayLayer::update(dt);

        updateOBSPlayback(this);
    }

    void onQuit() {
        separate_song::music_playback::stop();

        obsPlaybackRequested = false;
        obsPlaybackAttempted = false;

        PlayLayer::onQuit();
    }
};
