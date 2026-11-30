
#pragma once

#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

namespace obsjukebox {
namespace android {

struct Song {
    std::string name;
    std::string filePath;
};

class SongManager {
public:
    // Add a custom song
    bool addSong(
        const std::string& name,
        const std::string& filePath
    );

    // Remove a song by index
    bool removeSong(std::size_t index);

    // Select a song
    bool selectSong(std::size_t index);

    // Retrieve song information
    bool getSong(std::size_t index, Song& result) const;

    // Retrieve the currently selected song
    bool getSelectedSong(Song& result) const;

    // Song information
    std::size_t getSongCount() const;
    int getSelectedIndex() const;

    // Clear the song list
    void clear();

private:
    mutable std::mutex m_mutex;

    std::vector<Song> m_songs;

    int m_selectedIndex = -1;
};

// Access the song manager
SongManager& getSongManager();

} // namespace android
} // namespace obsjukebox
