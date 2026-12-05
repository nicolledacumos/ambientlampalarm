#include "room.h"
#include "config.h"

namespace room {

static State current = State::Unknown;
static uint32_t lastSeenMs = 0;       // restarted by detections, touches and radar loss
static uint32_t detectedSinceMs = 0;
static bool detecting = false;
static bool fast = false;

State state() { return current; }
uint32_t quietForMs(uint32_t nowMs) { return nowMs - lastSeenMs; }
uint32_t emptyAfterMs() { return fast ? kRoomEmptyTestMs : kRoomEmptyMs; }
void setFastTest(bool on) { fast = on; }
bool fastTest() { return fast; }

void noteActivity(uint32_t nowMs) {
  lastSeenMs = nowMs;
  current = State::Present;
}

Change update(bool radarConnected, bool detected, uint32_t nowMs) {
  if (!radarConnected) {              // no evidence either way: keep the state
    lastSeenMs = nowMs;
    detecting = false;
    return Change::None;
  }

  if (!detected) {
    detecting = false;
  } else {
    if (!detecting) detectedSinceMs = nowMs;
    detecting = true;
    lastSeenMs = nowMs;               // any detection, however brief, delays "empty"
  }

  const bool confirmed = detecting && nowMs - detectedSinceMs >= kRoomConfirmMs;
  if (confirmed && current != State::Present) {
    current = State::Present;
    return Change::BecameOccupied;
  }
  if (!detecting && current != State::Empty && quietForMs(nowMs) >= emptyAfterMs()) {
    current = State::Empty;
    return Change::BecameEmpty;
  }
  return Change::None;
}

}  // namespace room
