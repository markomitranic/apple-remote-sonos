/**
 * Journal: every line the firmware prints goes to Serial and into a small
 * ring buffer, which the web page reads over Wi-Fi. Serial never waits for a
 * reader, so lines nobody reads over USB are dropped there, not delayed.
 */

#pragma once

#include <mutex>

const uint32_t JOURNAL_SIZE = 100;

struct JournalLine {
  uint32_t id;
  uint32_t at;
  String text;
};

JournalLine journal[JOURNAL_SIZE];
uint32_t journalCount = 0;
std::mutex journalLock;


/**
 * Prints one formatted line to Serial and keeps it for the web page.
 * @example say("Volume %+d", 5); // "Volume +5"
 */
void say(const char* format, ...) {
  char text[192];
  va_list args;
  va_start(args, format);
  vsnprintf(text, sizeof(text), format, args);
  va_end(args);

  Serial.println(text);

  std::lock_guard<std::mutex> lock(journalLock);
  journal[journalCount % JOURNAL_SIZE] = { journalCount, millis(), text };
  journalCount++;
}


/**
 * Quotes text as a JSON string.
 * @example jsonText("a \"b\""); // "\"a \\\"b\\\"\""
 */
String jsonText(String text) {
  text.replace("\\", "\\\\");
  text.replace("\"", "\\\"");
  return "\"" + text + "\"";
}


/**
 * Lists the kept lines from id `since` onwards as a JSON array, oldest first.
 * @example journalSince(41); // [{"id":41,"at":5120,"text":"Volume +5"}]
 */
String journalSince(uint32_t since) {
  std::lock_guard<std::mutex> lock(journalLock);

  uint32_t oldest = journalCount > JOURNAL_SIZE ? journalCount - JOURNAL_SIZE : 0;
  String json = "[";

  for (uint32_t id = max(since, oldest); id < journalCount; id++) {
    const JournalLine& line = journal[id % JOURNAL_SIZE];
    if (json.length() > 1) json += ",";
    json += "{\"id\":" + String(line.id) + ",\"at\":" + String(line.at) + ",\"text\":" + jsonText(line.text) + "}";
  }

  return json + "]";
}
