# Apple Remote for Sonos

The aluminium Apple Remote controls the Living Room Sonos. A XIAO ESP32-C6 with a KY-022 IR receiver reads the remote and sends UPnP commands to the speaker over Wi-Fi.

Build guide with parts, box and wiring: https://claude.ai/artifact/3CEyyA1qwHNMfeqPDHwYV6

## Simulator

Runs the real firmware on this Mac, with a web remote standing in for the IR receiver.

```sh
cp firmware/AppleRemoteSonos/settings.example.h firmware/AppleRemoteSonos/settings.h
python3 sim/server.py          # drives the speaker in settings.h
python3 sim/server.py --fake   # drives a fake speaker, nothing in the house changes
python3 sim/server.py --fake --lag 3   # the fake takes 3 seconds to apply each change
```

Then open http://localhost:8765. Click or hold the buttons, or use the arrow keys, Space, Enter and M. The page shows the speaker's volume, mute and playback, plus the firmware's serial output.

`sim/fakes` holds small host versions of the Arduino core, WiFi, HTTPClient (libcurl) and IRremote. The firmware compiles against them unchanged.

## Flashing the board

1. Open `firmware/AppleRemoteSonos/AppleRemoteSonos.ino` in Arduino IDE 2.
2. Install the board package *esp32 by Espressif Systems* and the library *IRremote by Armin Joachimsmeyer*.
3. Fill in `settings.h` with the Wi-Fi name and password. It stays out of git.
4. Under Tools pick *XIAO_ESP32C6*, set *USB CDC On Boot* to *Enabled*, then upload.

## Living Room

The Living Room is a stereo pair of two Play:1 speakers. 192.168.1.150 leads the pair and takes the commands. 192.168.1.40 is hidden behind it. Reserve both addresses in the router.

The Play:1 at .150 usually answers in about 15 ms, but sometimes takes 3 to 6 seconds. The firmware waits up to 4 seconds per request.

## Slow speakers

Presses never wait on the speaker. They add up in a pending batch: volume steps sum, play and mute toggles cancel in pairs, skips count. A separate task sends the batch as soon as the speaker has answered the previous one, so on a normal day every tap goes out right away. Three taps on + during a 3 second stall arrive as one +6.
