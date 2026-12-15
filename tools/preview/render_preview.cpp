// Renders Alfred's expressions and a bounce to PPM images so the face can be checked without the board.
#include <cstdio>
#include <string>
#include <vector>

#include "alfred_face.h"
#include "alfred_render.h"

using namespace alfred;

static void writePpm(const std::string& path, const Canvas& c) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%d %d\n255\n", c.w, c.h);
    for (int i = 0; i < c.w * c.h; i++) {
        uint16_t p = c.px[i];
        unsigned char rgb[3] = {static_cast<unsigned char>(((p >> 11) & 0x1F) * 255 / 31), static_cast<unsigned char>(((p >> 5) & 0x3F) * 255 / 63), static_cast<unsigned char>((p & 0x1F) * 255 / 31)};
        std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);
}

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "build/preview";
    std::vector<uint16_t> px(360 * 360);
    Canvas c{px.data(), 360, 360};
    struct Named { Expression e; const char* name; } list[] = {
        {Expression::Neutral, "neutral"}, {Expression::Happy, "happy"}, {Expression::Curious, "curious"},
        {Expression::Sleepy, "sleepy"}, {Expression::Alert, "alert"}, {Expression::Sad, "sad"}};
    for (const Named& n : list) {
        Face f(7);
        f.lookAt(0, 0);
        f.setExpression(n.e);
        for (int i = 0; i < 150; i++) f.update(1.0f / 60.0f);
        // Wait for a moment when the eyes are open so every picture shows the expression itself.
        for (int i = 0; i < 600 && f.blinkAmount() > 0.0f; i++) f.update(1.0f / 60.0f);
        renderFace(c, f.shape());
        writePpm(dir + "-" + n.name + ".ppm", c);
    }
    // A bounce: frames around the first wall hits.
    Face f(3);
    f.bounce(4.0f, 380.0f);
    int saved = 0;
    float prevMin = 1e9f;
    for (int i = 0; i < 60 * 4 && saved < 3; i++) {
        f.update(1.0f / 60.0f);
        FaceShape s = f.shape();
        float m = std::min(s.eye[0].rx, s.eye[0].ry);
        if (m < 31.0f && prevMin >= 31.0f) {  // just squashed by an impact
            renderFace(c, s);
            writePpm(dir + "-bounce" + std::to_string(saved++) + ".ppm", c);
        }
        prevMin = m;
    }
    std::printf("wrote %zu expressions and %d bounce frames to %s-*.ppm\n", sizeof(list) / sizeof(list[0]), saved, dir.c_str());
    return 0;
}
