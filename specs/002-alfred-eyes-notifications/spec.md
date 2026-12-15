# 002: Alfred, animated eyes and "time to move" alerts

Status: core built and tested on a PC; firmware wiring and on-device checks still to do (section 6).

## 1. What Alfred is
A friendly assistant on the round display. Two white dots act as eyes and a curved line as a mouth. They blink, look around, squash and stretch when they bump the edge of the glass, and change expression. The first real job: **tell you when to leave for a calendar event**.

![Alfred's expressions](../../docs/images/alfred-expressions.png)
(Top row: alert, three bounce frames. Then curious, happy, neutral, sad, sleepy.)

## 2. Behaviour
| Moment | What you see |
|---|---|
| Idle | Neutral face, eyes drift, a blink every 2 to 6 seconds, mouth a gentle smile. |
| Touch | The nearest dot is pushed away from your finger and springs back. |
| 15 minutes before you must leave | **Curious**: wide eyes, one slightly bigger, head-tilt. |
| Time to leave (start - travel - 5 min buffer) | **Alert**: big eyes, open mouth, dots bounce across the screen every 15 s until dismissed. |
| After the event started | **Sad**: frown, bounces every 8 s. |
| Dismissed by tapping | Quiet until the next, more urgent level. |

Rules that are tested: each (event, level) is announced once; the most urgent alert wins, then the earliest event; dots never leave the glass; a time jump cannot break the physics; behaviour is repeatable for a given seed.

## 3. Hardware (from Waveshare's wiki for the ESP32-S3-Touch-LCD-1.85C and this repo)
- 1.85 inch round LCD, 360 x 360, ST77916 over QSPI, CST816 capacitive touch, ESP32-S3R8 with 16 MB flash and 8 MB octal PSRAM, PCF85063 RTC, PCM5101 speaker DAC, microphone, TF card, MX1.25 battery connector.
- Pins listed on the wiki (check them): LCD data on GPIO 46, 45, 42, 41, clock GPIO 40, chip select GPIO 21, tearing-effect GPIO 18, backlight GPIO 5, reset via the I/O expander (EXIO2); touch on I2C SDA GPIO 11, SCL GPIO 10, interrupt GPIO 4, reset EXIO1.
- **The wiki has a V1 and V2 table**: in V2, GPIO 2 becomes I2S_MCLK, GPIO 15 becomes PA_CTRL (amplifier enable), and GPIO 10/11 are the I2C bus. Read the revision printed on your board before touching audio code. This repo's `lib/waveshare-drivers` and `include/config/Config.h` already carry working mappings for the screen and touch.
- Performance (LVGL's Espressif notes, which apply to any framebuffer in PSRAM): double buffers in PSRAM reduce time spent flushing; the Waveshare round-display template warns that a frame buffer in PSRAM can limit the maximum pixel clock. The face avoids full-screen filled gradients: it draws two eyes and one stroke per frame. **The 30 fps target has not been measured on the board.**

## 4. Design
- `lib/alfred_core` (no Arduino or ESP headers): `alfred_face` (dots, spring physics, bounce, squash and stretch, blink, expressions, gaze), `alfred_render` (anti-aliased ellipses and curves into RGB565, clipped to the glass), `alfred_alerts` (leave-by time, alert levels, queue with dismissal).
- `src/alfred/AlfredScreen`: calls face and alerts once per frame and draws into a 360 x 360 RGB565 buffer (the existing `FrameBuffer::getBuffer()`). Also plain C++.
- Why plain C++: so the logic can be tested in seconds on a PC, and previewed as images, before any flashing.

## 5. Check it
```bash
make test      # 21 tests with g++ only, warnings are errors
make preview   # renders build/preview-sheet.png with every expression and bounce frames
```

## 6. Still to do on the device (not verified here)
1. **Build**: `pio run`. `src/alfred/` is not in `build_src_filter` yet on purpose, so the existing firmware builds unchanged. To enable: add `+<alfred/>` to `build_src_filter` and see 2.
2. **Wire into `main.cpp`**:
   ```cpp
   #include "alfred/AlfredScreen.h"
   static AlfredScreen alfred;
   // in loop(), in place of the current screen drawing:
   FrameBuffer& fb = FrameBuffer::getInstance();   // use the project's accessor
   fb.beginFrame();
   alfred.tick(millis(), nowEpoch(), fb.getBuffer());
   fb.markAllDirty();
   fb.endFrame();
   // in the touch handler: alfred.onTouch(x, y);  and for a tap on an active alert: alfred.dismissCurrent(nowEpoch());
   ```
   `nowEpoch()` comes from the PCF85063 RTC (set it from network time at start).
3. **Calendar source**: fetch upcoming events from the integration apps (the repo already has per-user API configuration) into `alerts().setEvents(...)` every few minutes; add travel minutes per event (a default, then per-event). Not built: no calendar client exists in the repo yet.
4. **Measure**: frames per second and heap with the face running; if below 30 fps, draw only the dirty rectangle (`Face::shape()` gives the bounds).
5. **Sound**: a short chime on MoveNow through the PCM5101 (check the board revision pins first).
6. **Display text**: show the event title and "Leave in N min" as small text under the mouth (needs a font renderer; none is in the core).

## 7. Open questions
Which calendar (Google, Microsoft, Home Assistant, an ICS URL)? Where does travel time come from (fixed per event, a maps service, or the owner's habit)? Should Alfred speak, or only look and chime?
