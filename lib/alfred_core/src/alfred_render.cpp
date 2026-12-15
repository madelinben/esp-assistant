#include "alfred_render.h"

#include <algorithm>
#include <cmath>

namespace alfred {
namespace {

bool onGlass(int x, int y) {
    float dx = x + 0.5f - kCentre, dy = y + 0.5f - kCentre;
    return dx * dx + dy * dy <= 180.0f * 180.0f;
}

/** Mixes `colour` over the pixel with coverage 0..1. */
void blend(Canvas& c, int x, int y, uint16_t colour, float cover) {
    if (cover <= 0.0f || x < 0 || y < 0 || x >= c.w || y >= c.h || !onGlass(x, y)) return;
    uint16_t& dst = c.px[y * c.w + x];
    if (cover >= 0.999f) { dst = colour; return; }
    auto mix = [&](int shift, int mask) {
        int a = (dst >> shift) & mask, b = (colour >> shift) & mask;
        return static_cast<uint16_t>(static_cast<int>(a + (b - a) * cover + 0.5f) << shift);
    };
    dst = mix(11, 0x1F) | mix(5, 0x3F) | mix(0, 0x1F);
}

}  // namespace

void fillEllipse(Canvas& c, float cx, float cy, float rx, float ry, uint16_t colour) {
    if (rx < 0.5f || ry < 0.5f) return;
    int x0 = std::max(0, static_cast<int>(std::floor(cx - rx - 1))), x1 = std::min(c.w - 1, static_cast<int>(std::ceil(cx + rx + 1)));
    int y0 = std::max(0, static_cast<int>(std::floor(cy - ry - 1))), y1 = std::min(c.h - 1, static_cast<int>(std::ceil(cy + ry + 1)));
    float m = std::min(rx, ry);
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float nx = (x + 0.5f - cx) / rx, ny = (y + 0.5f - cy) / ry;
            // Distance to the edge in pixels (exact for circles, close for ellipses) gives smooth edges.
            float d = (std::sqrt(nx * nx + ny * ny) - 1.0f) * m;
            blend(c, x, y, colour, 0.5f - d);
        }
    }
}

void strokeCurve(Canvas& c, float x0, float y0, float x1, float y1, float x2, float y2, float thickness, uint16_t colour) {
    constexpr int kSegments = 24;
    float px[kSegments + 1], py[kSegments + 1];
    for (int i = 0; i <= kSegments; i++) {
        float t = static_cast<float>(i) / kSegments, u = 1 - t;
        px[i] = u * u * x0 + 2 * u * t * x1 + t * t * x2;
        py[i] = u * u * y0 + 2 * u * t * y1 + t * t * y2;
    }
    float half = thickness * 0.5f;
    int bx0 = std::max(0, static_cast<int>(std::floor(std::min({x0, x1, x2}) - half - 1)));
    int bx1 = std::min(c.w - 1, static_cast<int>(std::ceil(std::max({x0, x1, x2}) + half + 1)));
    int by0 = std::max(0, static_cast<int>(std::floor(std::min({y0, y1, y2}) - half - 1)));
    int by1 = std::min(c.h - 1, static_cast<int>(std::ceil(std::max({y0, y1, y2}) + half + 1)));
    for (int y = by0; y <= by1; y++) {
        for (int x = bx0; x <= bx1; x++) {
            float best = 1e9f, fx = x + 0.5f, fy = y + 0.5f;
            for (int i = 0; i < kSegments; i++) {  // distance to each little straight piece
                float ax = px[i], ay = py[i], bx = px[i + 1] - ax, by = py[i + 1] - ay;
                float len2 = bx * bx + by * by;
                float t = len2 > 0 ? std::clamp(((fx - ax) * bx + (fy - ay) * by) / len2, 0.0f, 1.0f) : 0.0f;
                best = std::min(best, std::hypot(fx - (ax + t * bx), fy - (ay + t * by)));
            }
            blend(c, x, y, colour, 0.5f + half - best);
        }
    }
}

void renderFace(Canvas& c, const FaceShape& s, const Palette& p) {
    std::fill(c.px, c.px + static_cast<size_t>(c.w) * c.h, p.background);
    for (const EyeShape& e : s.eye) fillEllipse(c, e.cx, e.cy, e.rx, e.ry, p.eye);
    const MouthShape& m = s.mouth;
    if (!m.visible) return;
    float bend = m.curve * 0.5f * m.halfWidth;  // positive curve = corners up = smile
    if (m.open > 0.05f) {
        fillEllipse(c, m.cx, m.cy, m.halfWidth * 0.45f, 6.0f + m.open * 20.0f, p.mouth);
    } else {
        strokeCurve(c, m.cx - m.halfWidth, m.cy, m.cx, m.cy + bend * 2.0f, m.cx + m.halfWidth, m.cy, 7.0f, p.mouth);
    }
}

}  // namespace alfred
