# XMAS-tree

This sketch is designed to make a 3d lights for xmas tree.

## Hardware
1. board: Arduino Uno Rev4 WiFi
1. leds: 500 WS2812 with RGB color order
1. microphone: MAX9814
1. ir receiver: KY-022

## WiFi
If you have a wifi on board then create `secret.h` with `secret.h.example` as a reference, else, set `IS_WIFI_ON` to `0`. Also, it is good idea to turn off the wifi during debugging as long it takes a lot of time on startup.

## Leds
I've used some random WS2812 led strings. I could say that all of led strips are different and parameters have to be adjusted in `led_settings.h`.

### Colors
Colors in the code are ordinary sRGB, as on a screen. `color.cpp` converts them for the strip with two settings from `led_settings.h`:

- `LED_GAMMA` fixes mixed colors and half tones. `2.2` matches sRGB. Raise it if colors look pale, lower it if dark colors disappear.
- `LED_CORRECTION` fixes white: how much of red, green and blue to use to get white.

The easiest way to tune them is **Color tuning** on the control page of [xmas-tree-calibration](https://github.com/rogozhin/xmas-tree-calibration). To do the same without it, open in a browser (`<tree>` is the address of the tree):

1. `http://<tree>/color?color=fff` to show white. Turn shuffle off first (`http://<tree>/shuffle` switches it), or the preset will change in 2 minutes.
1. `http://<tree>/correction?red=255&green=138&blue=80` and change the numbers until it is as white as a white screen nearby. Keep the largest one at 255. If white is yellow or orange, raise blue; if it is pink, raise green; if it is blue, lower blue.
1. `http://<tree>/color?color=888`: gray has to be the same white, only darker. Then `color=f80` has to be orange, not yellow. If it is not, change `gamma` (it is x10): `http://<tree>/correction?gamma=24`.
1. Put the numbers to `led_settings.h` (red, green and blue in hex), as they are lost after restart.

Without wifi, set `LED_CORRECTION_MODE` to `1` and tune white with the IR remote (check `irCorrection()`).

In the code, call `ledsShow()` and `colorSet...()` instead of `FastLED.show()`, `setBrightness()` and `setCorrection()`.

### 3d leds
To place leds onto right position in 3d, update `led_matrix.hpp` data from [xmas-tree-calibration](https://github.com/rogozhin/xmas-tree-calibration).

## Microphone
If do not have it or do not want to use it, set
`IS_SOUND_ON` to `0`.

Sound modes (preset 7):

| mode | look | IR button |
| --- | --- | --- |
| 1 | color zones for bass, mids and treble, the pitch changes the color: red - orange, yellow - cyan, blue - violet | |
| 2 | warm white, the louder the music, the more leds are bright | |
| 3 | equalizer | |
| 4 | round | |
| 5 | color spectrum: like 6, but the color of every height depends on its loudness, and the colors move while the music plays, speed is adjustable | 8 |
| 6 | spectrum: a rainbow, every height is as bright as its own frequency | 9 |

Button 7 turns the sound preset on and then switches all the modes one by one.

Sound levels adapt to the volume in about 10 seconds. If the tree reacts to silence, raise `minSpan` in `sound.cpp`; if quiet music is not visible, lower it.

## IR
I believe, any receiver will be good, just map buttons.

## Upload over WiFi (OTA)
Arduino IDE can upload the sketch over the network with the [ArduinoOTA](https://github.com/JAndrassy/ArduinoOTA) library (install it from the Library Manager).

1. Set `SECRET_OTA_PASS` in `secret.h` (see `secret.h.example`). Without it, OTA is disabled.
1. Copy `tools/platform.local.txt` next to `platform.txt` of the board package (macOS: `~/Library/Arduino15/packages/arduino/hardware/renesas_uno/<version>/`) and restart the IDE. Repeat it after every update of the package.
1. Flash the sketch over USB once.
1. Select the network port `xmas-tree` in the IDE and upload as usual. The IDE asks for the password from `secret.h`.

`tools/platform.local.txt` uses `curl` instead of the `arduinoOTA` tool from the library docs: that tool gives up after 10 seconds, which is not enough for this board.

The sketch has to be smaller than 120 KB (half of the flash), as the new one is stored next to the running one. The leds freeze during the upload. The password is sent over plain HTTP, so use it only in a network you trust. There is no rollback: if the new sketch does not start, flash it over USB.
