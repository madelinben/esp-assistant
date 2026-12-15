#include "alfred_face.h"

#include <algorithm>
#include <cmath>

namespace alfred {
namespace {

constexpr float kEyeRadius = 36.0f;
constexpr float kSpring = 90.0f;         // pull towards home
constexpr float kDamping = 14.0f;
constexpr float kSquashSpring = 260.0f;  // squash and stretch spring back to 1
constexpr float kSquashDamping = 11.0f;
constexpr float kRestitution = 0.86f;
constexpr float kMaxStep = 1.0f / 120.0f;
constexpr float kMaxFrame = 0.1f;  // never simulate more than this per update call
constexpr float kBlinkSeconds = 0.18f;

struct Params {
    float openCap, size, curve, mouthOpen, tilt;
};

Params paramsFor(Expression e) {
    switch (e) {
        case Expression::Happy:   return {0.62f, 1.00f, 1.00f, 0.0f, 0.0f};   // eyes squint up, big smile
        case Expression::Curious: return {1.00f, 1.08f, 0.10f, 0.0f, 0.35f};  // wide, slight tilt
        case Expression::Sleepy:  return {0.40f, 0.95f, 0.05f, 0.0f, 0.0f};   // half closed
        case Expression::Alert:   return {1.00f, 1.25f, -0.05f, 0.55f, 0.0f}; // big eyes, mouth open
        case Expression::Sad:     return {0.80f, 0.96f, -0.80f, 0.0f, -0.25f};
        default:                  return {1.00f, 1.00f, 0.20f, 0.0f, 0.0f};
    }
}

float ease(float current, float target, float dt, float rate = 6.0f) {
    return current + (target - current) * std::min(1.0f, rate * dt);
}

}  // namespace

Face::Face(uint32_t seed) : rng_(seed) {
    eye_[0].home = {kCentre - 72.0f, kCentre - 24.0f};
    eye_[1].home = {kCentre + 72.0f, kCentre - 24.0f};
    for (Eye& e : eye_) e.pos = e.home;
    scheduleBlink();
}

void Face::scheduleBlink() { blinkTimer_ = rng_.range(2.0f, 6.0f); }

void Face::lookAt(float x, float y) {
    gazeTarget_ = {std::clamp(x, -1.0f, 1.0f), std::clamp(y, -1.0f, 1.0f)};
    nextGaze_ = 3.0f;  // hold a requested gaze for a moment before idle wandering resumes
}

void Face::poke(float px, float py) {
    Eye* best = &eye_[0];
    float bestD = 1e9f;
    for (Eye& e : eye_) {
        float d = std::hypot(e.pos.x - px, e.pos.y - py);
        if (d < bestD) { bestD = d; best = &e; }
    }
    float dx = best->pos.x - px, dy = best->pos.y - py;
    float len = std::max(1.0f, std::hypot(dx, dy));
    best->vel.x += dx / len * 320.0f;
    best->vel.y += dy / len * 320.0f;
}

void Face::bounce(float seconds, float speed) {
    bounceLeft_ = std::max(0.0f, seconds);
    for (Eye& e : eye_) {
        float a = rng_.range(0.0f, 6.2831853f);
        e.vel = {std::cos(a) * speed, std::sin(a) * speed};
    }
}

void Face::collide(Eye& e) {
    float dx = e.pos.x - kCentre, dy = e.pos.y - kCentre;
    float r = std::hypot(dx, dy);
    float limit = kBoundRadius - kEyeRadius * 0.6f;
    if (r <= limit || r == 0) return;
    float nx = dx / r, ny = dy / r;
    e.pos = {kCentre + nx * limit, kCentre + ny * limit};
    float vn = e.vel.x * nx + e.vel.y * ny;
    if (vn <= 0) return;  // already moving back inwards
    e.vel.x -= (1.0f + kRestitution) * vn * nx;
    e.vel.y -= (1.0f + kRestitution) * vn * ny;
    // Hit harder, squash more: flatten along the wall normal, bulge sideways.
    float impact = std::min(vn / 380.0f, 1.0f);
    bool horizontal = std::fabs(nx) > std::fabs(ny);
    float flatten = -impact * 9.0f, bulge = impact * 6.0f;
    (horizontal ? e.vsx : e.vsy) += flatten;
    (horizontal ? e.vsy : e.vsx) += bulge;
}

void Face::step(float h) {
    const bool flying = bounceLeft_ > 0;
    for (Eye& e : eye_) {
        if (!flying) {
            Vec2 want = {e.home.x + gaze_.x * 26.0f, e.home.y + gaze_.y * 20.0f};
            e.vel.x += (kSpring * (want.x - e.pos.x) - kDamping * e.vel.x) * h;
            e.vel.y += (kSpring * (want.y - e.pos.y) - kDamping * e.vel.y) * h;
        }
        e.pos.x += e.vel.x * h;
        e.pos.y += e.vel.y * h;
        collide(e);
        e.vsx += (-kSquashSpring * (e.sx - 1.0f) - kSquashDamping * e.vsx) * h;
        e.vsy += (-kSquashSpring * (e.sy - 1.0f) - kSquashDamping * e.vsy) * h;
        e.sx = std::clamp(e.sx + e.vsx * h, 0.45f, 1.6f);
        e.sy = std::clamp(e.sy + e.vsy * h, 0.45f, 1.6f);
    }
}

void Face::update(float dt) {
    dt = std::clamp(dt, 0.0f, kMaxFrame);
    if (dt == 0.0f) return;
    time_ += dt;

    // Expression parameters ease towards the target values.
    Params p = paramsFor(target_);
    openCap_ = ease(openCap_, p.openCap, dt);
    size_ = ease(size_, p.size, dt);
    curve_ = ease(curve_, p.curve, dt);
    mouthOpen_ = ease(mouthOpen_, p.mouthOpen, dt);
    tilt_ = ease(tilt_, p.tilt, dt);

    // Idle gaze wandering (sleepy faces hardly move).
    nextGaze_ -= dt;
    if (nextGaze_ <= 0) {
        float amount = target_ == Expression::Sleepy ? 0.2f : 0.8f;
        gazeTarget_ = {rng_.range(-amount, amount), rng_.range(-amount * 0.6f, amount * 0.6f)};
        nextGaze_ = rng_.range(1.5f, 4.0f);
    }
    gaze_.x = ease(gaze_.x, gazeTarget_.x, dt, 8.0f);
    gaze_.y = ease(gaze_.y, gazeTarget_.y, dt, 8.0f);

    // Blinking.
    if (blinkPhase_ < 0) {
        blinkTimer_ -= dt;
        if (blinkTimer_ <= 0) blinkPhase_ = 0;
    } else {
        blinkPhase_ += dt / kBlinkSeconds;
        if (blinkPhase_ >= 1.0f) { blinkPhase_ = -1; scheduleBlink(); }
    }

    if (bounceLeft_ > 0) bounceLeft_ = std::max(0.0f, bounceLeft_ - dt);

    for (float left = dt; left > 0; left -= kMaxStep) step(std::min(left, kMaxStep));
}

float Face::blinkAmount() const {
    if (blinkPhase_ < 0) return 0.0f;
    return blinkPhase_ < 0.5f ? blinkPhase_ * 2.0f : (1.0f - blinkPhase_) * 2.0f;  // down then up
}

FaceShape Face::shape() const {
    FaceShape s{};
    for (int i = 0; i < 2; i++) {
        const Eye& e = eye_[i];
        float open = std::max(0.04f, openCap_ * (1.0f - blinkAmount()));
        float side = i == 0 ? -1.0f : 1.0f;
        float curiousBoost = (target_ == Expression::Curious && i == 1) ? 1.12f : 1.0f;
        s.eye[i].cx = e.pos.x;
        s.eye[i].cy = e.pos.y + side * tilt_ * 6.0f;
        s.eye[i].rx = kEyeRadius * size_ * curiousBoost * e.sx;
        s.eye[i].ry = kEyeRadius * size_ * curiousBoost * e.sy * open;
    }
    float mx = (eye_[0].pos.x + eye_[1].pos.x) * 0.5f;
    s.mouth = {mx, kCentre + 78.0f, 46.0f, curve_, mouthOpen_, !isBouncing()};
    return s;
}

}  // namespace alfred
