
#pragma once

#include <cstdint>
#include <optional>

namespace separate_song::audio_tap {

void install();
void shutdown();

void enable(bool enabled);
bool enabled();

std::optional<uint64_t> wallAtDspClock(
    unsigned long long clock
);

std::optional<int> dspIndex();

}
