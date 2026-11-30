
#include "AudioTap.hpp"

#include <atomic>

namespace separate_song::audio_tap {

namespace {

std::atomic<bool> captureEnabled{true};
std::atomic<bool> initialized{false};

}

void install() {
    initialized.store(true);
}

void shutdown() {
    initialized.store(false);
    captureEnabled.store(false);
}

void enable(bool value) {
    captureEnabled.store(value);
}

bool enabled() {
    return captureEnabled.load();
}

std::optional<uint64_t> wallAtDspClock(
    unsigned long long clock
) {
    (void)clock;

    return std::nullopt;
}

std::optional<int> dspIndex() {
    return std::nullopt;
}

}
