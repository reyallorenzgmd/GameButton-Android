
#pragma once

#include <optional>
#include <string>

namespace separate_song::jukebox_link {

struct SongInfo {
    int songID = 0;
    std::string uniqueID;
    std::string name;
    std::string artist;
    std::string path;
    int startOffset = 0;
    bool isDefault = false;
};

bool initialize();
void shutdown();

bool isAvailable();

std::optional<SongInfo> getActiveSong(int songID);

}
