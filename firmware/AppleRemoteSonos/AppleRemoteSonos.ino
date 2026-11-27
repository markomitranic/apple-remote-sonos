/**
 * Apple Remote to Sonos bridge.
 * Reads the aluminium Apple Remote through a 38 kHz IR receiver and sends
 * the matching UPnP command to one Sonos speaker over Wi-Fi.
 *
 * Presses are collected into one pending batch. A separate sender task ships
 * the batch once it has settled and the speaker answered the previous one,
 * so a slow speaker never makes the remote miss a press.
 */

#define DECODE_NEC
#include <IRremote.hpp>
#include <WiFi.h>
#include <HTTPClient.h>
#include <mutex>
#include "settings.h"

const uint8_t IR_PIN = D2;
const int TAP_STEP = 2;
const int RAMP_STEP = 1;
const uint32_t RAMP_AFTER_MS = 350;
const uint32_t RAMP_EVERY_MS = 200;
const uint32_t SAME_PRESS_MS = 150;
const uint32_t SETTLE_MS = 500;

enum AppleButton : uint8_t {
  MENU = 0x01,
  PLAY = 0x02,
  NEXT = 0x03,
  PREVIOUS = 0x04,
  VOLUME_UP = 0x05,
  VOLUME_DOWN = 0x06,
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
  uint32_t firstPressAt = 0;

  bool isEmpty() const {
    return !volume && !tracks && !togglePlayback && !toggleMute;
  }
};

Held held = {};
Batch pending;
std::mutex pendingLock;


/**
 * Sends one SOAP action to the speaker and returns the response body.
 * Returns an empty string when Wi-Fi is down or Sonos answers with an error.
 * @example sonos("AVTransport", "Next"); // "<s:Envelope>..."
 */
String sonos(const char* service, const char* action, const String& args = "") {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi is down, skipped " + String(action));
    return "";
  }

  String type = String("urn:schemas-upnp-org:service:") + service + ":1";
  String body =
    "<?xml version=\"1.0\"?>"
    "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
    "<s:Body><u:" + String(action) + " xmlns:u=\"" + type + "\">"
    "<InstanceID>0</InstanceID>" + args +
    "</u:" + String(action) + "></s:Body></s:Envelope>";

  HTTPClient http;
  http.begin(String("http://") + SONOS_IP + ":1400/MediaRenderer/" + service + "/Control");
  http.setTimeout(4000);
  http.addHeader("Content-Type", "text/xml; charset=\"utf-8\"");
  http.addHeader("SOAPACTION", "\"" + type + "#" + action + "\"");

  uint32_t startedAt = millis();
  int status = http.POST(body);
  String response = status == 200 ? http.getString() : "";
  http.end();

  Serial.printf("%s %s -> %d in %u ms\n", service, action, status, millis() - startedAt);
  return response;
}


/**
 * Moves the speaker volume up or down by a number of steps.
 * @example changeVolume(-2); // two steps quieter
 */
void changeVolume(int steps) {
  Serial.printf("Volume %+d\n", steps);
  sonos("RenderingControl", "SetRelativeVolume", "<Channel>Master</Channel><Adjustment>" + String(steps) + "</Adjustment>");
}


/**
 * Pauses when something is playing, plays otherwise.
 * @example togglePlayback();
 */
void togglePlayback() {
  bool isPlaying = sonos("AVTransport", "GetTransportInfo").indexOf("PLAYING") >= 0;

  if (isPlaying) {
    sonos("AVTransport", "Pause");
  } else {
    sonos("AVTransport", "Play", "<Speed>1</Speed>");
  }
}


/**
 * Mutes the speaker, or unmutes it when it is already muted.
 * @example toggleMute();
 */
void toggleMute() {
  bool isMuted = sonos("RenderingControl", "GetMute", "<Channel>Master</Channel>").indexOf("<CurrentMute>1") >= 0;
  sonos("RenderingControl", "SetMute", String("<Channel>Master</Channel><DesiredMute>") + (isMuted ? "0" : "1") + "</DesiredMute>");
}


/**
 * Skips forward for positive counts and back for negative ones, one track at a time.
 * @example skipTracks(-2); // two tracks back
 */
void skipTracks(int tracks) {
  for (int skipped = 0; skipped < abs(tracks); skipped++) {
    sonos("AVTransport", tracks > 0 ? "Next" : "Previous");
  }
}


/**
 * Adds a change to the pending batch. Toggles cancel out in pairs, numbers add up.
 * @example collect({ .volume = 2 }); // two steps louder, eventually
 */
void collect(const Batch& change) {
  std::lock_guard<std::mutex> lock(pendingLock);

  if (pending.isEmpty()) pending.firstPressAt = millis();

  pending.volume += change.volume;
  pending.tracks += change.tracks;
  pending.togglePlayback ^= change.togglePlayback;
  pending.toggleMute ^= change.toggleMute;
}


/**
 * Hands over the pending batch once its first press is SETTLE_MS old, and starts a fresh one.
 * Returns an empty batch while there is nothing to send or it is still settling.
 * @example takeSettled(millis()); // { .volume = 6 }
 */
Batch takeSettled(uint32_t now) {
  std::lock_guard<std::mutex> lock(pendingLock);

  bool isSettling = now - pending.firstPressAt < SETTLE_MS;
  if (pending.isEmpty() || isSettling) return {};

  Batch batch = pending;
  pending = {};
  return batch;
}


/**
 * Sends one batch to the speaker, waiting for each answer before the next request.
 * @example send({ .volume = 6, .toggleMute = true });
 */
void send(const Batch& batch) {
  if (batch.volume) changeVolume(batch.volume);
  if (batch.toggleMute) toggleMute();
  if (batch.togglePlayback) togglePlayback();
  if (batch.tracks) skipTracks(batch.tracks);
}


/**
 * Sender task. Picks up a settled batch whenever the previous one is done.
 * @example xTaskCreate(sendForever, "sonos", 8192, nullptr, 1, nullptr);
 */
void sendForever(void*) {
  for (;;) {
    send(takeSettled(millis()));
    delay(10);
  }
}


/**
 * Collects the change for a fresh button press.
 * @example press(VOLUME_UP); // two steps louder
 */
void press(uint8_t button) {
  switch (button) {
    case VOLUME_UP:   collect({ .volume = TAP_STEP }); break;
    case VOLUME_DOWN: collect({ .volume = -TAP_STEP }); break;
    case NEXT:        collect({ .tracks = 1 }); break;
    case PREVIOUS:    collect({ .tracks = -1 }); break;
    case PLAY:        collect({ .togglePlayback = true }); break;
    case MENU:        collect({ .toggleMute = true }); break;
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
 * Sorts one decoded IR frame into a new press or a held button.
 * @example handle(0x0B, false, millis()); // volume up press
 */
void handle(uint8_t command, bool isRepeatFrame, uint32_t now) {
  uint8_t button = command >> 1;
  bool isHeld = isRepeatFrame || (button == held.button && now - held.lastSeen < SAME_PRESS_MS);

  if (isHeld) {
    held.lastSeen = now;
    ramp(now);
    return;
  }

  held = { button, now, now, now };
  Serial.printf("Button 0x%02X\n", button);
  press(button);
}


void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

  Serial.print("Joining " + String(WIFI_NAME));
  for (int tries = 0; tries < 40 && WiFi.status() != WL_CONNECTED; tries++) {
    delay(250);
    Serial.print(".");
  }

  bool isOnline = WiFi.status() == WL_CONNECTED;
  Serial.println(isOnline ? " online at " + WiFi.localIP().toString() : " failed, retrying in the background");
}


void setup() {
  Serial.begin(115200);
  connectWifi();
  IrReceiver.begin(IR_PIN);
  xTaskCreate(sendForever, "sonos", 8192, nullptr, 1, nullptr);
  Serial.println("Listening for the Apple Remote");
}


void loop() {
  if (!IrReceiver.decode()) return;

  IRData frame = IrReceiver.decodedIRData;
  IrReceiver.resume();

  if (frame.protocol != APPLE) return;
  handle(frame.command, frame.flags & IRDATA_FLAGS_IS_REPEAT, millis());
}
