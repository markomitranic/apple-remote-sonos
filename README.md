# Apple Remote for Sonos

The aluminium Apple Remote controls the Living Room Sonos. A XIAO ESP32-C6 with a KY-022 IR receiver reads the remote and sends UPnP commands to the speaker over Wi-Fi.

Build guide with parts, box and wiring: https://claude.ai/artifact/3CEyyA1qwHNMfeqPDHwYV6

## Web page

The board serves a page at http://apple-remote.local with the same buttons as the remote, the room's volume, mute and playback, and the firmware's log. Page buttons go through the same code as infrared presses, so it is a full stand-in for the remote and the way to see the log without a USB cable. Arrow keys, Space, Enter and M work too.

## Flashing the board

1. Open `firmware/AppleRemoteSonos/AppleRemoteSonos.ino` in Arduino IDE 2.
2. Install the board package *esp32 by Espressif Systems* and the library *IRremote by Armin Joachimsmeyer*.
3. Fill in `settings.h` with the Wi-Fi name, password and Sonos room. It stays out of git.
4. Under Tools pick *XIAO_ESP32C6*, set *USB CDC On Boot* to *Enabled*, then upload.

## Updating over Wi-Fi

After the first USB flash, the board takes new firmware over Wi-Fi, guarded by the Wi-Fi password from `settings.h`.

```sh
cd firmware/AppleRemoteSonos
arduino-cli compile -b esp32:esp32:XIAO_ESP32C6:CDCOnBoot=cdc --output-dir /tmp/apple-remote .
python3 ~/Library/Arduino15/packages/esp32/hardware/esp32/*/tools/espota.py \
  -i apple-remote.local -a '<wifi password>' -f /tmp/apple-remote/AppleRemoteSonos.ino.bin
```

## Finding the speaker

`settings.h` names a room, not an address, so the speakers can get any address from the router. At boot the board finds a Sonos over mDNS and asks it which speaker leads the room. For a stereo pair, that is the visible half. When a request can't reach the speaker, the board looks it up again and retries that request, so a new address never needs a restart.

The Play:1 leading the Living Room usually answers in about 15 ms, but sometimes takes 3 to 6 seconds. The firmware waits up to 4 seconds per request.

## Slow speakers

Presses never wait on the speaker. They add up in a pending batch: volume steps sum, play and mute toggles cancel in pairs, skips count. A separate task sends the batch as soon as the speaker has answered the previous one, so on a normal day every tap goes out right away. Three taps on + during a 3 second stall arrive as one +6.
