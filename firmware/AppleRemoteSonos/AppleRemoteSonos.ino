/**
 * Apple Remote to Sonos bridge.
 * Reads the aluminium Apple Remote through a 38 kHz IR receiver and sends
 * the matching UPnP command to one Sonos room over Wi-Fi. Menu brings every
 * speaker together and back home. The board also serves a web page with the
 * same buttons, the room's volume, its groups and the log.
 */

#define DECODE_NEC
#include <IRremote.hpp>
#include <ArduinoOTA.h>
#include "settings.h"
#include "journal.h"
#include "sonos.h"
#include "buttons.h"
#include "web.h"

const uint8_t IR_PIN = D2;
const uint8_t BUSY_LED = LED_BUILTIN;
const uint8_t LED_ON = LOW;
const uint8_t LED_OFF = HIGH;
const uint32_t READ_ROOM_EVERY_MS = 1000;


/**
 * Sender task. Ships the pending batch whenever the previous one is done, with the
 * busy light on while the speakers work, and keeps the room state fresh while the
 * web page is open.
 * @example xTaskCreate(sendForever, "sonos", 8192, nullptr, 1, nullptr);
 */
void sendForever(void*) {
  readHouse();
  uint32_t readAt = 0;

  for (;;) {
    Batch batch = takePending();

    if (hasChanges(batch)) {
      uint32_t startedAt = millis();
      digitalWrite(BUSY_LED, LED_ON);
      send(batch);
      digitalWrite(BUSY_LED, LED_OFF);
      say("Done in %u ms", millis() - startedAt);
      readAt = 0;
    }

    if (isWatched() && millis() - readAt >= READ_ROOM_EVERY_MS) {
      readAt = millis();
      readRoom();
    }

    delay(10);
  }
}


/**
 * Joins the strongest access point of the Wi-Fi network, not the first one heard.
 * Waits up to 10 seconds before carrying on and retrying in the background.
 * @example connectWifi(); // "Online at 192.168.1.17 via f0:87:56:1c:b8:b0, channel 6, -58 dBm"
 */
void connectWifi() {
  WiFi.onEvent(reportWifi);
  WiFi.mode(WIFI_STA);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

  say("Joining %s", WIFI_NAME);
  for (int tries = 0; tries < 40 && WiFi.status() != WL_CONNECTED; tries++) {
    delay(250);
  }

  if (WiFi.status() != WL_CONNECTED) say("Wi-Fi failed, retrying in the background");
}


/**
 * Logs every Wi-Fi drop and join, with the access point, channel and signal.
 * @example WiFi.onEvent(reportWifi);
 */
void reportWifi(arduino_event_id_t event, arduino_event_info_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    say("Wi-Fi dropped, reason %d", info.wifi_sta_disconnected.reason);
  }

  if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    say("Online at %s via %s, channel %d, %d dBm",
      WiFi.localIP().toString().c_str(), WiFi.BSSIDstr().c_str(), WiFi.channel(), WiFi.RSSI());
  }
}


/**
 * Accepts firmware updates over Wi-Fi, guarded by the Wi-Fi password.
 * @example startUpdates(); // arduino-cli upload --protocol network
 */
void startUpdates() {
  ArduinoOTA.setHostname("apple-remote");
  ArduinoOTA.setMdnsEnabled(false);
  ArduinoOTA.setPassword(WIFI_PASSWORD);
  ArduinoOTA.onStart([]() { say("Receiving new firmware over Wi-Fi"); });
  ArduinoOTA.onError([](ota_error_t error) { say("Firmware update failed, error %d", error); });
  ArduinoOTA.begin();
}


/**
 * Hands one decoded Apple Remote frame to the buttons.
 * @example readRemote();
 */
void readRemote() {
  if (!IrReceiver.decode()) return;

  IRData frame = IrReceiver.decodedIRData;
  IrReceiver.resume();

  if (frame.protocol != APPLE) return;
  handle(frame.command >> 1, frame.flags & IRDATA_FLAGS_IS_REPEAT, millis());
}


void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(BUSY_LED, OUTPUT);
  digitalWrite(BUSY_LED, LED_OFF);
  connectWifi();
  MDNS.begin("apple-remote");
  startWeb();
  startUpdates();
  IrReceiver.begin(IR_PIN);
  xTaskCreate(sendForever, "sonos", 8192, nullptr, 1, nullptr);
  say("Listening for the Apple Remote, page at http://apple-remote.local");
}


void loop() {
  web.handleClient();
  ArduinoOTA.handle();
  readRemote();
}
