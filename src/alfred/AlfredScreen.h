#pragma once
// Glue between the firmware and Alfred's face. It needs only plain C++ (no Arduino headers), so it is
// compiled and tested on a PC too. The firmware calls tick() every frame with the time and the frame buffer.
#include <cstdint>

#include "alfred_alerts.h"
#include "alfred_face.h"
#include "alfred_render.h"

class AlfredScreen {
public:
    explicit AlfredScreen(uint32_t seed = 1, int bufferMinutes = 5) : face_(seed), alerts_(bufferMinutes) {}

    alfred::AlertQueue& alerts() { return alerts_; }
    alfred::Face& face() { return face_; }

    /** A finger on the glass at screen position (x, y): the nearest eye gets pushed. */
    void onTouch(int x, int y) { face_.poke(static_cast<float>(x), static_cast<float>(y)); }

    /** The user acknowledged the current alert (for example by tapping). */
    void dismissCurrent(int64_t nowEpoch);

    /**
     * Advance and draw one frame.
     * nowMs: milliseconds since boot (for animation). nowEpoch: wall-clock seconds (from the RTC or network time).
     * buffer: 360 x 360 RGB565 pixels. Returns the alert level being shown.
     */
    alfred::AlertLevel tick(uint32_t nowMs, int64_t nowEpoch, uint16_t* buffer);

private:
    alfred::Face face_;
    alfred::AlertQueue alerts_;
    alfred::Alert shown_;
    uint32_t lastMs_ = 0;
    bool started_ = false;
    float untilNextAttention_ = 0;
};
