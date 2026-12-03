
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "AndroidManager.hpp"
#include "MusicPlayback.hpp"
#include "JukeboxLink.hpp"

using namespace geode::prelude;

namespace {

bool obsPlaybackRequested = false;

void startOBSPlayback(PlayLayer* layer) {
    if (!layer || !layer->m_level)
        return;

    auto& manager =
        obsjukebox::android::getAndroidManager();

    int songID = layer->m_level->m_songID;

    auto selected =
        separate_song::jukebox_link::getActiveSong(songID);

    if (!selected) {
        log::warn(
            "OBSJukebox Android: No OBS selection for song ID {}.",
            songID
        );
        return;
    }

    if (selected->path.empty()) {
        log::error(
            "OBSJukebox Android: Selected song has no valid file path."
        );
        return;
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
        return;
    }

    log::info(
        "OBSJukebox Android: OBS playback requested successfully."
    );
}

void updateOBSPlayback(PlayLayer* layer) {
    auto& manager =
        obsjukebox::android::getAndroidManager();

    bool obsMode =
        manager.getMode() ==
        obsjukebox::android::AudioMode::OBS;

    if (!obsMode) {
        if (obsPlaybackRequested) {
            separate_song::music_playback::stop();

            log::info(
                "OBSJukebox Android: Returning to Game music."
            );
        }

        obsPlaybackRequested = false;
        return;
    }

    if (!obsPlaybackRequested) {
        obsPlaybackRequested = true;
        startOBSPlayback(layer);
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

        updateOBSPlayback(this);
    }

    void update(float dt) {
        PlayLayer::update(dt);

        updateOBSPlayback(this);
    }

    void onQuit() {
        separate_song::music_playback::stop();

        obsPlaybackRequested = false;

        PlayLayer::onQuit();
    }
};

