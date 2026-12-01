/**
 * Web page at http://apple-remote.local: the remote's buttons, the room's
 * volume and the firmware's log, all served by this board. Button frames
 * from the page go through the same path as infrared ones.
 */

#pragma once

#include <WebServer.h>
#include <atomic>
#include "page.h"

WebServer web(80);
std::atomic<uint32_t> watchedAt{0};


/**
 * Whether the page asked for the room state in the last few seconds.
 * @example isWatched(); // true while the page is open
 */
bool isWatched() {
  return millis() - watchedAt < 3000;
}


void servePage() {
  web.send(200, "text/html; charset=utf-8", PAGE);
}


/**
 * Describes the Wi-Fi link as JSON: access point, channel and signal in dBm.
 * @example wifiJson(); // {"ap":"f0:87:56:1c:b8:b0","channel":6,"signal":-58}
 */
String wifiJson() {
  return "{\"ap\":" + jsonText(WiFi.BSSIDstr()) + ",\"channel\":" + String(WiFi.channel()) + ",\"signal\":" + String(WiFi.RSSI()) + "}";
}


void serveState() {
  watchedAt = millis();
  uint32_t since = web.arg("since").toInt();

  web.send(200, "application/json",
    "{\"now\":" + String(millis()) + ",\"room\":" + roomJson() + ",\"wifi\":" + wifiJson() + ",\"log\":" + journalSince(since) + "}");
}


void serveFrame() {
  handle(web.arg("button").toInt(), web.arg("repeat") == "1", millis());
  web.send(204);
}


/**
 * Starts the web server and announces it over mDNS.
 * @example startWeb(); // http://apple-remote.local
 */
void startWeb() {
  web.on("/", HTTP_GET, servePage);
  web.on("/state", HTTP_GET, serveState);
  web.on("/frame", HTTP_POST, serveFrame);
  web.begin();
  MDNS.addService("http", "tcp", 80);
}
