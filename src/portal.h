#pragma once
#include <stdint.h>

// The phone page, on the lamp's own Wi-Fi. Off unless opened.
namespace portal {
bool open(uint32_t nowMs);
void close();
bool isOpen();
void update(uint32_t nowMs);          // call every loop pass; closes itself when unused
}
