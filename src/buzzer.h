#pragma once
#include <stdint.h>

// Passive piezo. Plays short patterns without blocking.
namespace buzzer {
enum class Pattern : uint8_t { Silent, Chirp, Ring, Count };

void begin();
void play(Pattern pattern, uint32_t nowMs);   // Chirp plays once; Ring repeats
void update(uint32_t nowMs);
}
