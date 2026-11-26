/**
 * Apple Remote to Sonos bridge.
 * Reads the aluminium Apple Remote through a 38 kHz IR receiver and sends
 * the matching UPnP command to one Sonos speaker over Wi-Fi.
 */

#define DECODE_NEC
#include <IRremote.hpp>
#include <WiFi.h>
#include <HTTPClient.h>
#include "settings.h"

const uint8_t IR_PIN = D2;
const int TAP_STEP = 2;
const int RAMP_STEP = 1;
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
};

struct Held {
  uint8_t button;
  uint32_t since;
  uint32_t lastSeen;
  uint32_t lastStep;
};

Held held = {};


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

  int status = http.POST(body);
  String response = status == 200 ? http.getString() : "";
  http.end();

  Serial.printf("%s %s -> %d\n", service, action, status);
  return response;
}


/**
 * Moves the speaker volume up or down by a number of steps.
 * @example changeVolume(-2); // two steps quieter
 */
void changeVolume(int steps) {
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
 * Runs the action for a fresh button press.
 * @example press(VOLUME_UP); // two steps louder
 */
void press(uint8_t button) {
  switch (button) {
    case VOLUME_UP:   changeVolume(TAP_STEP); break;
    case VOLUME_DOWN: changeVolume(-TAP_STEP); break;
    case PLAY:        togglePlayback(); break;
    case NEXT:        sonos("AVTransport", "Next"); break;
    case PREVIOUS:    sonos("AVTransport", "Previous"); break;
    case MENU:        toggleMute(); break;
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
  changeVolume(held.button == VOLUME_UP ? RAMP_STEP : -RAMP_STEP);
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
  Serial.println("Listening for the Apple Remote");
}


void loop() {
  if (!IrReceiver.decode()) return;

  IRData frame = IrReceiver.decodedIRData;
  IrReceiver.resume();

  if (frame.protocol != APPLE) return;
  handle(frame.command, frame.flags & IRDATA_FLAGS_IS_REPEAT, millis());
}
