#pragma once
// Alfred's face: two squishy dots (eyes) and a mouth, driven by simple physics.
// Pure C++17, no hardware headers. Units: pixels and seconds on a 360x360 round screen.
#include <cstdint>

namespace alfred {

constexpr float kScreen = 360.0f;
constexpr float kCentre = kScreen / 2.0f;
constexpr float kBoundRadius = 172.0f;  // dots may not leave this circle (the glass edge is 180)

struct Vec2 {
    float x = 0, y = 0;
};

enum class Expression : uint8_t { Neutral, Happy, Curious, Sleepy, Alert, Sad };

/** Everything the renderer needs for one frame. */
struct EyeShape {
    float cx, cy;  // centre
    float rx, ry;  // radii after squash/stretch, blink and expression
};
struct MouthShape {
    float cx, cy;
    float halfWidth;
    float curve;  // -1 frown .. +1 smile (pixels of bend = curve * 0.5 * halfWidth)
    float open;   // 0 closed line .. 1 open (filled)
    bool visible; // hidden while the dots fly about, so they do not cross it
};
struct FaceShape {
    EyeShape eye[2];
    MouthShape mouth;
};

/** Small deterministic random numbers (same seed, same behaviour: easy to test). */
class Rng {
public:
    explicit Rng(uint32_t seed = 1) : s_(seed ? seed : 1) {}
    uint32_t next() {
        s_ ^= s_ << 13;
        s_ ^= s_ >> 17;
        s_ ^= s_ << 5;
        return s_;
    }
    float unit() { return (next() >> 8) * (1.0f / 16777216.0f); }  // [0, 1)
    float range(float a, float b) { return a + (b - a) * unit(); }

private:
    uint32_t s_;
};

class Face {
public:
    explicit Face(uint32_t seed = 1);

    void setExpression(Expression e) { target_ = e; }
    Expression expression() const { return target_; }

    /** Where to look: x and y from -1 (left/up) to +1 (right/down). */
    void lookAt(float x, float y);

    /** A touch at screen position (px): the nearest eye is pushed away from it. */
    void poke(float px, float py);

    /** Launch both dots across the screen; they bounce off the edge (squashing) and return home after `seconds`. */
    void bounce(float seconds, float speed = 260.0f);

    /** Advance time. Large steps are split and capped, so a lag spike cannot blow the physics up. */
    void update(float dt);

    FaceShape shape() const;
    bool isBouncing() const { return bounceLeft_ > 0; }
    /** Blink progress 0 (open) .. 1 (closed), for tests and the renderer. */
    float blinkAmount() const;

private:
    struct Eye {
        Vec2 home, pos, vel;
        float sx = 1, sy = 1, vsx = 0, vsy = 0;  // squash and stretch (spring around 1)
    };
    void step(float h);
    void collide(Eye& e);
    void scheduleBlink();

    Eye eye_[2];
    Rng rng_;
    Expression target_ = Expression::Neutral;
    // Smoothed expression parameters (ease towards the target values).
    float openCap_ = 1, size_ = 1, curve_ = 0.2f, mouthOpen_ = 0, tilt_ = 0;
    Vec2 gaze_, gazeTarget_;
    float nextGaze_ = 2, bounceLeft_ = 0;
    float blinkTimer_ = 3, blinkPhase_ = -1;  // phase < 0: not blinking
    float time_ = 0;
};

}  // namespace alfred
