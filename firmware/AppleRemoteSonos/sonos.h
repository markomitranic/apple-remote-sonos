/**
 * Sonos: finds the speaker that leads SONOS_ROOM by name and sends it UPnP
 * actions on port 1400. When the speaker can't be reached, it is looked up
 * again and the action retried once, so new addresses never need a restart.
 * Only the sender task calls in here, so `speaker` needs no lock.
 */

#pragma once

#include <WiFi.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <mutex>

struct Reply {
  int status;
  String body;
};

struct Room {
  String speaker;
  bool isOnline = false;
  int volume = 0;
  bool isMuted = false;
  String playback;
};

String speaker;
Room room;
std::mutex roomLock;


/**
 * Posts one SOAP action to a Sonos and returns the status and response body.
 * The status is negative when the request failed. Logs changes and failures, not reads.
 * @example soap("192.168.1.149", "/MediaRenderer/AVTransport/Control", "AVTransport", "Next"); // { 200, "<s:Envelope>..." }
 */
Reply soap(const String& host, const String& path, const char* service, const char* action, const String& args = "") {
  String type = String("urn:schemas-upnp-org:service:") + service + ":1";
  String body =
    "<?xml version=\"1.0\"?>"
    "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
    "<s:Body><u:" + String(action) + " xmlns:u=\"" + type + "\">" + args +
    "</u:" + String(action) + "></s:Body></s:Envelope>";

  HTTPClient http;
  http.begin("http://" + host + ":1400" + path);
  http.setTimeout(4000);
  http.addHeader("Content-Type", "text/xml; charset=\"utf-8\"");
  http.addHeader("SOAPACTION", "\"" + type + "#" + action + "\"");

  uint32_t startedAt = millis();
  int status = http.POST(body);
  String response = status == 200 ? http.getString() : "";
  http.end();

  bool isRead = String(action).startsWith("Get");
  if (!isRead || status != 200) say("%s %s at %s -> %d in %u ms", service, action, host.c_str(), status, millis() - startedAt);

  return { status, response };
}


/**
 * Reads the text inside the first matching XML tag.
 * @example tagValue("<CurrentVolume>25</CurrentVolume>", "CurrentVolume"); // "25"
 */
String tagValue(const String& xml, const char* tag) {
  String open = "<" + String(tag) + ">";
  int start = xml.indexOf(open);
  if (start < 0) return "";

  start += open.length();
  return xml.substring(start, xml.indexOf("<", start));
}


/**
 * Picks the address of the room's visible member from a GetZoneGroupState reply.
 * The hidden half of a stereo pair shares the room name, so it is skipped.
 * @example roomLeader(topology); // "192.168.1.149"
 */
String roomLeader(String topology) {
  topology.replace("&lt;", "<");
  topology.replace("&gt;", ">");
  topology.replace("&quot;", "\"");

  String name = "ZoneName=\"" + String(SONOS_ROOM) + "\"";
  for (int at = topology.indexOf(name); at >= 0; at = topology.indexOf(name, at + 1)) {
    String member = topology.substring(topology.lastIndexOf("<", at), topology.indexOf(">", at));
    if (member.indexOf("Invisible=\"1\"") >= 0) continue;

    int host = member.indexOf("http://") + 7;
    return member.substring(host, member.indexOf(":", host));
  }

  return "";
}


/**
 * Finds the speaker that leads SONOS_ROOM by asking the Sonos speakers found over mDNS.
 * Returns an empty string when none answers or the room does not exist.
 * @example findSpeaker(); // "192.168.1.149"
 */
String findSpeaker() {
  int found = MDNS.queryService("sonos", "tcp");

  for (int i = 0; i < found; i++) {
    Reply topology = soap(MDNS.address(i).toString(), "/ZoneGroupTopology/Control", "ZoneGroupTopology", "GetZoneGroupState");
    if (topology.status != 200) continue;

    String leader = roomLeader(topology.body);
    if (leader.isEmpty()) say("No room called %s", SONOS_ROOM);
    else say("%s is at %s", SONOS_ROOM, leader.c_str());
    return leader;
  }

  say("None of %d Sonos speakers answered", found);
  return "";
}


/**
 * Sends one SOAP action to the current speaker once, without searching when it fails.
 * @example ask("RenderingControl", "GetVolume", "<Channel>Master</Channel>"); // { 200, "<s:Envelope>..." }
 */
Reply ask(const char* service, const char* action, const String& args = "") {
  return soap(speaker, "/MediaRenderer/" + String(service) + "/Control", service, action, "<InstanceID>0</InstanceID>" + args);
}


/**
 * Sends one SOAP action to the room and returns the response body. Looks the speaker
 * up again and retries once when it can't be reached. Returns an empty string on failure.
 * @example sonos("AVTransport", "Next"); // "<s:Envelope>..."
 */
String sonos(const char* service, const char* action, const String& args = "") {
  if (WiFi.status() != WL_CONNECTED) {
    say("Wi-Fi is down, skipped %s", action);
    return "";
  }

  if (speaker.isEmpty()) speaker = findSpeaker();
  if (speaker.isEmpty()) return "";

  Reply reply = ask(service, action, args);
  if (reply.status != HTTPC_ERROR_CONNECTION_REFUSED) return reply.body;

  say("Lost %s at %s, looking again", SONOS_ROOM, speaker.c_str());
  speaker = findSpeaker();
  if (speaker.isEmpty()) return "";

  return ask(service, action, args).body;
}


/**
 * Moves the room volume up or down by a number of steps.
 * @example changeVolume(-5); // five steps quieter
 */
void changeVolume(int steps) {
  say("Volume %+d", steps);
  sonos("RenderingControl", "SetRelativeVolume", "<Channel>Master</Channel><Adjustment>" + String(steps) + "</Adjustment>");
}


/**
 * Pauses when something is playing, plays otherwise.
 * @example togglePlayback();
 */
void togglePlayback() {
  bool isPlaying = tagValue(sonos("AVTransport", "GetTransportInfo"), "CurrentTransportState") == "PLAYING";

  if (isPlaying) {
    sonos("AVTransport", "Pause");
  } else {
    sonos("AVTransport", "Play", "<Speed>1</Speed>");
  }
}


/**
 * Mutes the room, or unmutes it when it is already muted.
 * @example toggleMute();
 */
void toggleMute() {
  bool isMuted = tagValue(sonos("RenderingControl", "GetMute", "<Channel>Master</Channel>"), "CurrentMute") == "1";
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
 * Reads the room's volume, mute and playback into `room` for the web page.
 * Never searches for the speaker, only button presses do, so an open page can't stall them.
 * @example readRoom(); // room.volume == 25
 */
void readRoom() {
  if (speaker.isEmpty()) {
    std::lock_guard<std::mutex> lock(roomLock);
    room = {};
    return;
  }

  String volume = ask("RenderingControl", "GetVolume", "<Channel>Master</Channel>").body;
  String mute = ask("RenderingControl", "GetMute", "<Channel>Master</Channel>").body;
  String transport = ask("AVTransport", "GetTransportInfo").body;

  std::lock_guard<std::mutex> lock(roomLock);
  room.speaker = speaker;
  room.isOnline = !volume.isEmpty();
  room.volume = tagValue(volume, "CurrentVolume").toInt();
  room.isMuted = tagValue(mute, "CurrentMute") == "1";
  room.playback = tagValue(transport, "CurrentTransportState");
}


/**
 * Describes the room as JSON for the web page.
 * @example roomJson(); // {"name":"Living Room","speaker":"192.168.1.149","online":true,...}
 */
String roomJson() {
  std::lock_guard<std::mutex> lock(roomLock);

  return String("{\"name\":") + jsonText(SONOS_ROOM) +
    ",\"speaker\":" + jsonText(room.speaker) +
    ",\"online\":" + (room.isOnline ? "true" : "false") +
    ",\"volume\":" + String(room.volume) +
    ",\"muted\":" + (room.isMuted ? "true" : "false") +
    ",\"playback\":" + jsonText(room.playback) + "}";
}
