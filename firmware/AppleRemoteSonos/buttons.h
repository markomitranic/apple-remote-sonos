/**
 * Buttons: turns Apple Remote frames into presses and collects them into one
 * pending batch. The sender task ships the batch as soon as the speaker has
 * answered the previous one, so a slow speaker never makes the remote miss a
 * press, and presses made meanwhile add up.
 */

#pragma once

#include <mutex>

const int TAP_STEP = 5;
const int RAMP_STEP = 2;
const uint32_t RAMP_AFTER_MS = 350;
const uint32_t RAMP_EVERY_MS = 200;
const uint32_t SAME_PRESS_MS = 150;

enum AppleButton : uint8_t {
  MENU = 0x01,
  PLAY = 0x02,
  NEXT = 0x03,
  PREVIOUS = 0x04,
  VOLUME_UP = 0x05,
  VOLUME_DOWN = 0x06,
  CENTER = 0x2E,
  PLAY_PAUSE = 0x2F,
};

struct Held {
  uint8_t button;
  uint32_t since;
  uint32_t lastSeen;
  uint32_t lastStep;
};

struct Batch {
  int volume = 0;
  int tracks = 0;
  bool togglePlayback = false;
  bool toggleMute = false;
  bool switchLayout = false;
};

Held held = {};
Batch pending;
std::mutex pendingLock;


/**
 * Adds a change to the pending batch. Toggles cancel out in pairs, numbers add up.
 * @example collect({ .volume = 5 }); // five steps louder, eventually
 */
void collect(const Batch& change) {
  std::lock_guard<std::mutex> lock(pendingLock);

  pending.volume += change.volume;
  pending.tracks += change.tracks;
  pending.togglePlayback ^= change.togglePlayback;
  pending.toggleMute ^= change.toggleMute;
  pending.switchLayout ^= change.switchLayout;
}


/**
 * Hands over everything pressed since the last call and starts a fresh batch.
 * @example takePending(); // { .volume = 6 }
 */
Batch takePending() {
  std::lock_guard<std::mutex> lock(pendingLock);

  Batch batch = pending;
  pending = {};
  return batch;
}


bool hasChanges(const Batch& batch) {
  return batch.volume || batch.tracks || batch.togglePlayback || batch.toggleMute || batch.switchLayout;
}


/**
 * Sends one batch, waiting for each answer before the next request. Reads the house
 * first, so playback goes to whoever leads SONOS_ROOM's group right now.
 * @example send({ .volume = 6, .toggleMute = true });
 */
void send(const Batch& batch) {
  if (WiFi.status() != WL_CONNECTED) return say("Wi-Fi is down, skipped a press");

  House house = readHouse();
  if (house.empty()) return;
  if (named(house, SONOS_ROOM).id.isEmpty()) return say("No speaker called %s", SONOS_ROOM);

  if (batch.switchLayout) house = switchLayout(house);
  Speaker leader = leaderOf(house, named(house, SONOS_ROOM));

  if (batch.volume || batch.switchLayout) changeVolume(house, batch.volume);
  if (batch.toggleMute) toggleMute(leader);
  if (batch.togglePlayback) togglePlayback(leader);
  if (batch.tracks) skipTracks(leader, batch.tracks);
}


/**
 * Collects the change for a fresh button press.
 * @example press(VOLUME_UP); // five steps louder
 */
void press(uint8_t button) {
  switch (button) {
    case VOLUME_UP:   collect({ .volume = TAP_STEP }); break;
    case VOLUME_DOWN: collect({ .volume = -TAP_STEP }); break;
    case NEXT:        collect({ .tracks = 1 }); break;
    case PREVIOUS:    collect({ .tracks = -1 }); break;
    case PLAY:        collect({ .togglePlayback = true }); break;
    case PLAY_PAUSE:  collect({ .togglePlayback = true }); break;
    case CENTER:      collect({ .toggleMute = true }); break;
    case MENU:        collect({ .switchLayout = true }); break;
  }
}


/**
 * Ramps the volume while + or − stays held, after a short pause.
 * Other held buttons do nothing, so a held play button never toggles twice.
 * @example ramp(millis());
 */
void ramp(uint32_t now) {
  bool isVolume = held.button == VOLUME_UP || held.button == VOLUME_DOWN;
  bool isWaiting = now - held.since < RAMP_AFTER_MS || now - held.lastStep < RAMP_EVERY_MS;
  if (!isVolume || isWaiting) return;

  held.lastStep = now;
  collect({ .volume = held.button == VOLUME_UP ? RAMP_STEP : -RAMP_STEP });
}


/**
 * Sorts one frame into a new press or a held button. Frames come from IR or the web page.
 * @example handle(VOLUME_UP, false, millis()); // five steps louder
 */
void handle(uint8_t button, bool isRepeatFrame, uint32_t now) {
  bool isHeld = isRepeatFrame || (button == held.button && now - held.lastSeen < SAME_PRESS_MS);

  if (isHeld) {
    held.lastSeen = now;
    ramp(now);
    return;
  }

  held = { button, now, now, now };
  say("Button 0x%02X", button);
  press(button);
}
