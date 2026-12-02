
#pragma once

#include <string>

namespace separate_song::music_playback {

bool initialize();

bool play(std::string const& path, float volume);

void update();

void stop();

void setVolume(float volume);

bool isPlaying();

}
