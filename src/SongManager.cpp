
#include "SongManager.hpp"

namespace obsjukebox {
namespace android {

bool SongManager::addSong(
    const std::string& name,
    const std::string& filePath
) {
    if (name.empty() || filePath.empty())
        return false;

    std::lock_guard<std::mutex> lock(m_mutex);

    m_songs.push_back({name, filePath});

    return true;
}

bool SongManager::removeSong(std::size_t index) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (index >= m_songs.size())
        return false;

    m_songs.erase(m_songs.begin() + index);

    if (m_songs.empty()) {
        m_selectedIndex = -1;
    }
    else if (m_selectedIndex == static_cast<int>(index)) {
        m_selectedIndex = -1;
    }
    else if (m_selectedIndex > static_cast<int>(index)) {
        --m_selectedIndex;
    }

    return true;
}

bool SongManager::selectSong(std::size_t index) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (index >= m_songs.size())
        return false;

    m_selectedIndex = static_cast<int>(index);

    return true;
}

bool SongManager::getSong(
    std::size_t index,
    Song& result
) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (index >= m_songs.size())
        return false;

    result = m_songs[index];

    return true;
}

bool SongManager::getSelectedSong(Song& result) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_selectedIndex < 0 ||
        static_cast<std::size_t>(m_selectedIndex) >= m_songs.size()) {
        return false;
    }

    result = m_songs[m_selectedIndex];

    return true;
}

std::size_t SongManager::getSongCount() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    return m_songs.size();
}

int SongManager::getSelectedIndex() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    return m_selectedIndex;
}

void SongManager::clear() {
    std::lock_guard<std::mutex> lock(m_mutex);

    m_songs.clear();
    m_selectedIndex = -1;
}

SongManager& getSongManager() {
    static SongManager manager;
    return manager;
}

} // namespace android
} // namespace obsjukebox
