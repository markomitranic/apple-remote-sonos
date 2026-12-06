/**
 * Sonos: reads every speaker and the leader of its group, sends UPnP actions
 * on port 1400 and switches between two layouts. Home puts SONOS_ROOM under
 * SONOS_LEADER and leaves every other speaker on its own, together puts every
 * speaker under SONOS_LEADER. Only the sender task calls in here, so `contact`
 * needs no lock.
 */

#pragma once

#include <WiFi.h>
#include <ESPmDNS.h>
#include <mutex>
#include <vector>

const uint32_t SONOS_TIMEOUT_MS = 4000;

struct Reply {
  int status;
  String body;
};

struct Speaker {
  String name;
  String id;
  String address;
  String leader;
};

using House = std::vector<Speaker>;

struct Room {
  House house;
  bool isOnline = false;
  int volume = 0;
  bool isMuted = false;
  String playback;
};

String contact;
Room room;
std::mutex roomLock;


/**
 * Reads everything a speaker sends until it hangs up or the request runs out of time.
 * @example readAll(client, startedAt); // "HTTP/1.1 200 OK\r\n..."
 */
String readAll(NetworkClient& client, uint32_t startedAt) {
  String text;
  uint8_t chunk[512];

  while ((client.connected() || client.available()) && millis() - startedAt < SONOS_TIMEOUT_MS) {
    int got = client.read(chunk, sizeof(chunk));
    if (got > 0) text.concat((const char*)chunk, got);
    else delay(1);
  }

  return text;
}


/**
 * Posts one SOAP action to a Sonos and returns the status and response body.
 * Plain HTTP/1.0 keeps HTTPClient and its TLS stack out of the firmware.
 * The status is -1 when the speaker can't be reached. Logs changes and failures, not reads.
 * @example soap("192.168.1.149", "/MediaRenderer/AVTransport/Control", "AVTransport", "Next"); // { 200, "<s:Envelope>..." }
 */
Reply soap(const String& host, const String& path, const char* service, const char* action, const String& args = "") {
  String type = String("urn:schemas-upnp-org:service:") + service + ":1";
  String body =
    "<?xml version=\"1.0\"?>"
    "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
    "<s:Body><u:" + String(action) + " xmlns:u=\"" + type + "\">" + args +
    "</u:" + String(action) + "></s:Body></s:Envelope>";

  uint32_t startedAt = millis();
  NetworkClient client;
  Reply reply = { -1, "" };

  if (client.connect(host.c_str(), 1400, SONOS_TIMEOUT_MS)) {
    client.print(
      "POST " + path + " HTTP/1.0\r\n"
      "Host: " + host + ":1400\r\n"
      "Content-Type: text/xml; charset=\"utf-8\"\r\n"
      "SOAPACTION: \"" + type + "#" + action + "\"\r\n"
      "Content-Length: " + String(body.length()) + "\r\n\r\n" + body);

    String response = readAll(client, startedAt);
    reply.status = response.substring(9, 12).toInt();
    if (reply.status == 200) reply.body = response.substring(response.indexOf("\r\n\r\n") + 4);
  }

  client.stop();

  bool isRead = String(action).startsWith("Get");
  if (!isRead || reply.status != 200) say("%s %s at %s -> %d in %u ms", service, action, host.c_str(), reply.status, millis() - startedAt);

  return reply;
}


/**
 * Sends one SOAP action to a speaker's MediaRenderer.
 * @example ask(speaker, "RenderingControl", "GetVolume", "<Channel>Master</Channel>"); // { 200, "<s:Envelope>..." }
 */
Reply ask(const Speaker& speaker, const char* service, const char* action, const String& args = "") {
  return soap(speaker.address, "/MediaRenderer/" + String(service) + "/Control", service, action, "<InstanceID>0</InstanceID>" + args);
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
 * Reads one attribute from an XML start tag.
 * @example attribute("<ZoneGroup Coordinator=\"RINCON_1\" ID=\"x\">", "Coordinator"); // "RINCON_1"
 */
String attribute(const String& tag, const char* name) {
  String open = " " + String(name) + "=\"";
  int start = tag.indexOf(open);
  if (start < 0) return "";

  start += open.length();
  return tag.substring(start, tag.indexOf("\"", start));
}


/**
 * Lists the visible speakers in a GetZoneGroupState reply, each with the id of its group's leader.
 * The hidden half of a stereo pair shares the room name, so it is skipped.
 * @example parseHouse(topology); // [{ "Vinyl Port", "RINCON_384…", "192.168.1.239", "RINCON_384…" }, ...]
 */
House parseHouse(String topology) {
  topology.replace("&lt;", "<");
  topology.replace("&gt;", ">");
  topology.replace("&quot;", "\"");

  House house;

  for (int group = topology.indexOf("<ZoneGroup "); group >= 0; group = topology.indexOf("<ZoneGroup ", group + 1)) {
    String leader = attribute(topology.substring(group, topology.indexOf(">", group)), "Coordinator");
    int groupEnd = topology.indexOf("</ZoneGroup>", group);

    for (int at = topology.indexOf("<ZoneGroupMember ", group); at >= 0 && at < groupEnd; at = topology.indexOf("<ZoneGroupMember ", at + 1)) {
      String member = topology.substring(at, topology.indexOf(">", at));
      if (attribute(member, "Invisible") == "1") continue;

      String location = attribute(member, "Location");
      int host = location.indexOf("//") + 2;
      house.push_back({ attribute(member, "ZoneName"), attribute(member, "UUID"), location.substring(host, location.indexOf(":", host)), leader });
    }
  }

  return house;
}


/**
 * Finds a speaker by its room name. Returns an empty speaker when there is none.
 * @example named(house, "Office").address; // "192.168.1.13"
 */
Speaker named(const House& house, const String& name) {
  for (const Speaker& speaker : house) {
    if (speaker.name == name) return speaker;
  }

  return {};
}


/**
 * Finds the speaker that leads the group a speaker plays in. That is the speaker itself when it plays alone.
 * @example leaderOf(house, named(house, "Living Room")).name; // "Vinyl Port"
 */
Speaker leaderOf(const House& house, const Speaker& speaker) {
  for (const Speaker& other : house) {
    if (other.id == speaker.leader) return other;
  }

  return {};
}


/**
 * Asks one speaker for the whole house. Returns an empty house when it doesn't answer.
 * @example askHouse("192.168.1.239").size(); // 3
 */
House askHouse(const String& address) {
  if (address.isEmpty()) return {};

  Reply reply = soap(address, "/ZoneGroupTopology/Control", "ZoneGroupTopology", "GetZoneGroupState");
  return reply.status == 200 ? parseHouse(reply.body) : House{};
}


/**
 * Asks every Sonos found over mDNS for the house until one answers.
 * @example searchHouse(); // "Found 3 speakers via 192.168.1.13"
 */
House searchHouse() {
  int found = MDNS.queryService("sonos", "tcp");

  for (int i = 0; i < found; i++) {
    String address = MDNS.address(i).toString();
    House house = askHouse(address);
    if (house.empty()) continue;

    say("Found %u speakers via %s", house.size(), address.c_str());
    contact = address;
    return house;
  }

  say("None of %d Sonos speakers answered", found);
  return {};
}


/**
 * Reads the house fresh, so commands always reach whoever leads right now.
 * Asks SONOS_LEADER when it is known, as the Port answers fastest, and searches
 * over mDNS when that fails. Returns an empty house when no speaker answers.
 * @example readHouse(); // [{ "Living Room", ... }, { "Vinyl Port", ... }, { "Office", ... }]
 */
House readHouse() {
  House house = askHouse(contact);
  if (house.empty()) house = searchHouse();

  String leader = named(house, SONOS_LEADER).address;
  if (!leader.isEmpty()) contact = leader;

  return house;
}


/**
 * The house as a layout wants it. Together puts every speaker under SONOS_LEADER.
 * Home puts only SONOS_ROOM there and leaves every other speaker on its own.
 * @example plan(house, false); // Living Room led by Vinyl Port, Office leading itself
 */
House plan(House house, bool isTogether) {
  String leader = named(house, SONOS_LEADER).id;

  for (Speaker& speaker : house) {
    bool joins = isTogether || speaker.name == SONOS_ROOM || speaker.name == SONOS_LEADER;
    speaker.leader = joins ? leader : speaker.id;
  }

  return house;
}


bool isLaidOut(const House& house, bool isTogether) {
  House wanted = plan(house, isTogether);

  for (size_t i = 0; i < house.size(); i++) {
    if (house[i].leader != wanted[i].leader) return false;
  }

  return true;
}


/**
 * Names the house's layout for the web page.
 * @example layoutName(house); // "home"
 */
const char* layoutName(const House& house) {
  if (isLaidOut(house, true)) return "together";
  if (isLaidOut(house, false)) return "home";
  return "mixed";
}


/**
 * Moves only the speakers that sit somewhere else than `wanted` has them. Future
 * leaders leave their groups first, so SONOS_LEADER is free before anyone joins it.
 * @example arrange(house, plan(house, true)); // Office joins Vinyl Port
 */
void arrange(const House& house, const House& wanted) {
  for (size_t i = 0; i < house.size(); i++) {
    bool leads = wanted[i].leader == wanted[i].id;
    if (leads && house[i].leader != house[i].id) ask(house[i], "AVTransport", "BecomeCoordinatorOfStandaloneGroup");
  }

  for (size_t i = 0; i < house.size(); i++) {
    bool leads = wanted[i].leader == wanted[i].id;
    if (leads || house[i].leader == wanted[i].leader) continue;

    ask(house[i], "AVTransport", "SetAVTransportURI",
      "<CurrentURI>x-rincon:" + wanted[i].leader + "</CurrentURI><CurrentURIMetaData></CurrentURIMetaData>");
  }
}


/**
 * Brings every speaker together under SONOS_LEADER, or back home when they already are.
 * Any other layout, from the Sonos app or AirPlay, counts as not together.
 * Returns the house as it is after the move.
 * @example switchLayout(house); // "All speakers together"
 */
House switchLayout(const House& house) {
  if (named(house, SONOS_LEADER).id.isEmpty()) {
    say("No speaker called %s", SONOS_LEADER);
    return house;
  }

  bool isTogether = isLaidOut(house, true);
  House wanted = plan(house, !isTogether);

  say(isTogether ? "Back home" : "All speakers together");
  arrange(house, wanted);
  return wanted;
}


/**
 * Moves SONOS_ROOM's volume by a number of steps and gives every speaker in its group
 * the same level, so the group moves as one. Zero steps only evens the group out.
 * @example changeVolume(house, 5); // Living Room 43 -> 48, Vinyl Port and Office set to 48
 */
void changeVolume(const House& house, int steps) {
  Speaker speaker = named(house, SONOS_ROOM);
  if (steps) say("Volume %+d", steps);

  Reply reply = ask(speaker, "RenderingControl", "SetRelativeVolume", "<Channel>Master</Channel><Adjustment>" + String(steps) + "</Adjustment>");
  String level = tagValue(reply.body, "NewVolume");
  if (level.isEmpty()) return;

  for (const Speaker& other : house) {
    if (other.leader != speaker.leader || other.id == speaker.id) continue;
    ask(other, "RenderingControl", "SetVolume", "<Channel>Master</Channel><DesiredVolume>" + level + "</DesiredVolume>");
  }
}


/**
 * Pauses when something is playing, plays otherwise.
 * @example togglePlayback(leader);
 */
void togglePlayback(const Speaker& leader) {
  bool isPlaying = tagValue(ask(leader, "AVTransport", "GetTransportInfo").body, "CurrentTransportState") == "PLAYING";

  if (isPlaying) {
    ask(leader, "AVTransport", "Pause");
  } else {
    ask(leader, "AVTransport", "Play", "<Speed>1</Speed>");
  }
}


/**
 * Mutes the whole group, or unmutes it when it is already muted.
 * @example toggleMute(leader);
 */
void toggleMute(const Speaker& leader) {
  bool isMuted = tagValue(ask(leader, "GroupRenderingControl", "GetGroupMute").body, "CurrentMute") == "1";
  ask(leader, "GroupRenderingControl", "SetGroupMute", String("<DesiredMute>") + (isMuted ? "0" : "1") + "</DesiredMute>");
}


/**
 * Skips forward for positive counts and back for negative ones, one track at a time.
 * @example skipTracks(leader, -2); // two tracks back
 */
void skipTracks(const Speaker& leader, int tracks) {
  for (int skipped = 0; skipped < abs(tracks); skipped++) {
    ask(leader, "AVTransport", tracks > 0 ? "Next" : "Previous");
  }
}


/**
 * Reads the house and SONOS_ROOM's volume, mute and playback into `room` for the web page.
 * Never searches over mDNS, only button presses do, so an open page can't stall them.
 * @example readRoom(); // room.volume == 25
 */
void readRoom() {
  House house = askHouse(contact);
  Speaker speaker = named(house, SONOS_ROOM);

  if (speaker.id.isEmpty()) {
    std::lock_guard<std::mutex> lock(roomLock);
    room = {};
    return;
  }

  Speaker leader = leaderOf(house, speaker);
  String volume = ask(speaker, "RenderingControl", "GetVolume", "<Channel>Master</Channel>").body;
  String mute = ask(leader, "GroupRenderingControl", "GetGroupMute").body;
  String transport = ask(leader, "AVTransport", "GetTransportInfo").body;

  std::lock_guard<std::mutex> lock(roomLock);
  room.house = house;
  room.isOnline = !volume.isEmpty();
  room.volume = tagValue(volume, "CurrentVolume").toInt();
  room.isMuted = tagValue(mute, "CurrentMute") == "1";
  room.playback = tagValue(transport, "CurrentTransportState");
}


/**
 * Lists the groups as JSON arrays of room names, each led by its first name.
 * @example groupsJson(house); // [["Vinyl Port","Living Room"],["Office"]]
 */
String groupsJson(const House& house) {
  String json = "[";

  for (const Speaker& leader : house) {
    if (leader.leader != leader.id) continue;
    if (json.length() > 1) json += ",";

    json += "[" + jsonText(leader.name);
    for (const Speaker& member : house) {
      if (member.leader == leader.id && member.id != leader.id) json += "," + jsonText(member.name);
    }
    json += "]";
  }

  return json + "]";
}


/**
 * Describes the room and its groups as JSON for the web page.
 * @example roomJson(); // {"name":"Living Room","leader":"Vinyl Port","speaker":"192.168.1.149","layout":"home",...}
 */
String roomJson() {
  std::lock_guard<std::mutex> lock(roomLock);

  return String("{\"name\":") + jsonText(SONOS_ROOM) +
    ",\"leader\":" + jsonText(SONOS_LEADER) +
    ",\"speaker\":" + jsonText(named(room.house, SONOS_ROOM).address) +
    ",\"online\":" + (room.isOnline ? "true" : "false") +
    ",\"volume\":" + String(room.volume) +
    ",\"muted\":" + (room.isMuted ? "true" : "false") +
    ",\"playback\":" + jsonText(room.playback) +
    ",\"layout\":" + jsonText(layoutName(room.house)) +
    ",\"groups\":" + groupsJson(room.house) + "}";
}
