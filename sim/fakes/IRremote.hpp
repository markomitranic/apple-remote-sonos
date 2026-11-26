/**
 * Host stand-in for the IRremote receiver.
 * Frames arrive on stdin, one per line, as the web remote sends them:
 * "frame 0B" for a full Apple frame with that command byte, "repeat" for a held button.
 */

#pragma once

#include <poll.h>
#include <string>
#include <unistd.h>
#include "Arduino.h"

enum decode_type_t { UNKNOWN, NEC, APPLE };

static const uint8_t IRDATA_FLAGS_IS_REPEAT = 0x01;

struct IRData {
  decode_type_t protocol = UNKNOWN;
  uint16_t command = 0;
  uint8_t flags = 0;
};

class IRReceiver {
public:
  void begin(uint8_t pin) {
    Serial.printf("IR receiver on pin %d, reading frames from the web remote\n", pin);
  }

  bool decode() {
    std::string line;
    if (!readLine(line)) return false;

    bool isRepeat = line == "repeat";
    bool isFrame = line.rfind("frame ", 0) == 0;
    if (!isRepeat && !isFrame) return false;

    decodedIRData.protocol = APPLE;
    decodedIRData.flags = isRepeat ? IRDATA_FLAGS_IS_REPEAT : 0;
    if (isFrame) decodedIRData.command = std::stoi(line.substr(6), nullptr, 16);
    return true;
  }

  void resume() {}

  IRData decodedIRData;

private:
  static bool readLine(std::string& line) {
    pollfd input = { STDIN_FILENO, POLLIN, 0 };
    if (poll(&input, 1, 5) <= 0) return false;

    char next;
    while (read(STDIN_FILENO, &next, 1) == 1) {
      if (next == '\n') return true;
      line += next;
    }

    std::exit(0);
  }
};

inline IRReceiver IrReceiver;
