/**
 * Builds the real firmware sketch for this Mac, with the fakes in sim/fakes
 * standing in for the ESP32 core, Wi-Fi, HTTP and the IR receiver.
 */

#include "Arduino.h"
#include "../firmware/AppleRemoteSonos/AppleRemoteSonos.ino"

int main() {
  setvbuf(stdout, nullptr, _IONBF, 0);
  setup();
  for (;;) loop();
}
