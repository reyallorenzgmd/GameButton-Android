
#pragma once

#include <optional>

#include <jukebox/managers/nong_manager.hpp>

namespace obsjukebox {
namespace android {

inline std::optional<asp::fs::Path> getActiveNongPath(
    int songID
) {
    auto nongs = jukebox::NongManager::get().getNongs(songID);

    if (!nongs || !*nongs)
        return std::nullopt;

    auto* activeSong = (*nongs)->active();

    if (!activeSong)
        return std::nullopt;

    return activeSong->path();
}

} // namespace android
} // namespace obsjukebox
