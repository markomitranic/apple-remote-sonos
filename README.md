# Apple Remote for Sonos

The aluminium Apple Remote controls the Living Room Sonos. A XIAO ESP32-C6 with a KY-022 IR receiver reads the remote and sends UPnP commands to the speakers over Wi-Fi.

| Button | Does |
|---|---|
| + / − | Volume of the whole group, 5 per tap, ramps while held |
| ⏮ / ⏭ | Previous / next track |
| ⏯ | Play / pause |
| Centre | Mute the whole group |
| Menu | All speakers together, or back home |

Build guide with parts, box and wiring: https://claude.ai/artifact/3CEyyA1qwHNMfeqPDHwYV6

## Web page

The board serves a page at http://apple-remote.local with the same buttons as the remote, the room's volume, mute and playback, which speakers play together, and the firmware's log. Page buttons go through the same code as infrared presses, so it is a full stand-in for the remote and the way to see the log without a USB cable. Arrow keys, Space, Enter and M work too.

On a phone the page is only the remote: a big wheel, Menu and play, and an LED that glows from a press until the board logs "Done in … ms". Add it to the home screen from http://apple-remote.local and it opens full screen like an app.

## Flashing the board

1. Open `firmware/AppleRemoteSonos/AppleRemoteSonos.ino` in Arduino IDE 2.
2. Install the board package *esp32 by Espressif Systems* and the library *IRremote by Armin Joachimsmeyer*.
3. Fill in `settings.h` with the Wi-Fi name, password, the Sonos room the remote controls and the speaker that leads its group. It stays out of git.
4. Under Tools pick *XIAO_ESP32C6*, set *USB CDC On Boot* to *Enabled*, then upload.

## Updating over Wi-Fi

After the first USB flash, the board takes new firmware over Wi-Fi, guarded by the Wi-Fi password from `settings.h`.

```sh
cd firmware/AppleRemoteSonos
arduino-cli compile -b esp32:esp32:XIAO_ESP32C6:CDCOnBoot=cdc --output-dir /tmp/apple-remote .
python3 ~/Library/Arduino15/packages/esp32/hardware/esp32/*/tools/espota.py \
  -i apple-remote.local -a '<wifi password>' -f /tmp/apple-remote/AppleRemoteSonos.ino.bin
```

## Finding the speakers

`settings.h` names rooms, not addresses, so the speakers can get any address from the router. Before each batch of presses the board asks the Vinyl Port for every speaker, its address and the leader of its group, which takes about 15 ms. When the Port doesn't answer, it finds another Sonos over mDNS and asks that one, so a new address never needs a restart.

Play, pause and skips go to whoever leads the Living Room's group right now: the Vinyl Port on a normal day, the Living Room itself when AirPlay or Spotify pulled it out on its own.

## Grouping

Menu switches between two layouts, both led by the Vinyl Port:

- **Home:** the Vinyl Port and the Living Room play together, every other speaker plays on its own.
- **Together:** every speaker plays with the Vinyl Port.

When every speaker already plays with the Port, Menu goes home. Any other layout, home or one made in the Sonos app, goes together. Only speakers in the wrong place are moved, so two presses always end at home.

Every volume press sets each speaker in the group to the Living Room's level, and so does every switch, so a group never drifts apart. The speakers' own levels are calibrated in the Sonos app, so the same number sounds right on each of them.

## Busy light

The XIAO's yellow LED is on while the board talks to the speakers, like an old hard drive light.

The Play:1 leading the Living Room usually answers in about 15 ms, but sometimes takes 3 to 6 seconds. The firmware waits up to 4 seconds per request.

## Slow speakers

Presses never wait on the speaker. They add up in a pending batch: volume steps sum, play and mute toggles cancel in pairs, skips count. A separate task sends the batch as soon as the speaker has answered the previous one, so on a normal day every tap goes out right away. Three taps on + during a 3 second stall arrive as one +6.

## Workflow

This project commits straight to `main`. No pull requests.
