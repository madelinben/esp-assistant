#pragma once
// Software renderer: draws Alfred's face into an RGB565 buffer (the same format as the display's frame buffer).
#include <cstdint>

#include "alfred_face.h"

namespace alfred {

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

struct Canvas {
    uint16_t* px;  // w * h pixels, row by row
    int w, h;
};

struct Palette {
    uint16_t background = rgb565(0, 0, 0);
    uint16_t eye = rgb565(250, 250, 250);
    uint16_t mouth = rgb565(250, 250, 250);
};

/** Anti-aliased filled ellipse. Pixels outside the round glass are left alone. */
void fillEllipse(Canvas& c, float cx, float cy, float rx, float ry, uint16_t colour);

/** Anti-aliased curved line from (x0,y0) to (x2,y2) bending towards (x1,y1), `thickness` pixels wide. */
void strokeCurve(Canvas& c, float x0, float y0, float x1, float y1, float x2, float y2, float thickness, uint16_t colour);

/** Clears the canvas and draws the whole face. */
void renderFace(Canvas& c, const FaceShape& s, const Palette& p = Palette());

}  // namespace alfred
