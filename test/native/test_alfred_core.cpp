#include <algorithm>
#include <cmath>
#include <vector>

#include "alfred_alerts.h"
#include "alfred_face.h"
#include "alfred_render.h"
#include "../../src/alfred/AlfredScreen.h"
#include "mini_test.h"

using namespace alfred;

static bool finiteShape(const FaceShape& s) {
    for (const EyeShape& e : s.eye)
        if (!std::isfinite(e.cx) || !std::isfinite(e.cy) || !std::isfinite(e.rx) || !std::isfinite(e.ry)) return false;
    return std::isfinite(s.mouth.cx) && std::isfinite(s.mouth.curve);
}
static float distFromCentre(const EyeShape& e) { return std::hypot(e.cx - kCentre, e.cy - kCentre); }

// ---- face physics --------------------------------------------------------------------------------------
TEST(dots_never_leave_the_glass_even_when_thrown_and_poked_all_the_time) {
    Face f(7);
    Rng r(99);
    for (int i = 0; i < 20000; i++) {
        if (i % 200 == 0) f.bounce(1.5f, 150.0f + r.unit() * 500.0f);
        if (i % 37 == 0) f.poke(r.range(0, 360), r.range(0, 360));
        f.update(1.0f / 60.0f);
        FaceShape s = f.shape();
        CHECK(finiteShape(s));
        for (const EyeShape& e : s.eye) {
            if (distFromCentre(e) > kBoundRadius + 0.5f) { CHECK(false); return; }
            CHECK(e.rx > 1.0f && e.ry >= 0.5f);
        }
    }
}

TEST(hitting_the_edge_squashes_the_dot_then_it_springs_back) {
    Face f(3);
    f.bounce(10.0f, 420.0f);
    float minScale = 10.0f, maxScale = 0.0f;
    for (int i = 0; i < 600; i++) {  // 10 s of flying and bouncing
        f.update(1.0f / 60.0f);
        FaceShape s = f.shape();
        minScale = std::min(minScale, std::min(s.eye[0].rx, s.eye[0].ry));
        maxScale = std::max(maxScale, std::max(s.eye[0].rx, s.eye[0].ry));
    }
    CHECK(minScale < 30.0f);  // resting radius is 36: squashed below it on impact
    CHECK(maxScale > 40.0f);  // and bulges sideways
    for (int i = 0; i < 180; i++) f.update(1.0f / 60.0f);  // 3 s after the bouncing stops
    FaceShape rest = f.shape();
    CHECK(!f.isBouncing());
    CHECK_NEAR(rest.eye[0].rx, 36.0f, 2.5f);
    CHECK_NEAR(rest.eye[0].ry, 36.0f, 2.5f * 36.0f / 36.0f + 36.0f * f.blinkAmount());
}

TEST(dots_return_home_after_bouncing) {
    Face f(5);
    f.bounce(1.0f);
    for (int i = 0; i < 60 * 6; i++) f.update(1.0f / 60.0f);
    FaceShape s = f.shape();
    CHECK(std::fabs(s.eye[0].cx - (kCentre - 72.0f)) < 30.0f);   // near home, allowing for idle gaze wandering
    CHECK(std::fabs(s.eye[1].cx - (kCentre + 72.0f)) < 30.0f);
}

TEST(a_big_time_jump_cannot_break_the_simulation) {
    Face f(1);
    f.bounce(3.0f, 600.0f);
    f.update(5.0f);   // e.g. the device was busy for 5 s
    f.update(-1.0f);  // nonsense input is ignored
    f.update(0.0f);
    CHECK(finiteShape(f.shape()));
    for (const EyeShape& e : f.shape().eye) CHECK(distFromCentre(e) <= kBoundRadius + 0.5f);
}

TEST(poke_pushes_the_nearest_dot_away_from_the_finger) {
    Face f(2);
    float before = f.shape().eye[0].cx;
    f.poke(before + 20.0f, f.shape().eye[0].cy);  // touch just to the right of the left eye
    for (int i = 0; i < 6; i++) f.update(1.0f / 60.0f);
    CHECK(f.shape().eye[0].cx < before - 1.0f);
}

// ---- blinking, expressions, determinism -----------------------------------------------------------------
TEST(blinks_every_few_seconds_and_closes_the_eyes_during_a_blink) {
    Face f(11);
    int blinks = 0;
    bool wasBlinking = false;
    float minRy = 1000;
    for (int i = 0; i < 60 * 60; i++) {  // one minute
        f.update(1.0f / 60.0f);
        bool b = f.blinkAmount() > 0.0f;
        if (b && !wasBlinking) blinks++;
        wasBlinking = b;
        minRy = std::min(minRy, f.shape().eye[0].ry);
    }
    CHECK(blinks >= 8 && blinks <= 30);
    CHECK(minRy < 8.0f);
}

TEST(expressions_ease_in_over_about_a_second) {
    Face f(1);
    f.setExpression(Expression::Happy);
    for (int i = 0; i < 60; i++) f.update(1.0f / 60.0f);
    FaceShape happy = f.shape();
    CHECK(happy.mouth.curve > 0.9f);                    // big smile
    CHECK(happy.eye[0].ry < 36.0f * 0.75f + 36.0f * f.blinkAmount() * 0.0f);  // squinting
    f.setExpression(Expression::Sleepy);
    for (int i = 0; i < 120; i++) f.update(1.0f / 60.0f);
    CHECK(f.shape().eye[0].ry < 36.0f * 0.55f || f.blinkAmount() > 0);
    f.setExpression(Expression::Alert);
    for (int i = 0; i < 120; i++) f.update(1.0f / 60.0f);
    FaceShape alert = f.shape();
    CHECK(alert.mouth.open > 0.4f);
    CHECK(alert.eye[0].rx > 36.0f * 1.15f);              // wide eyes
}

TEST(same_seed_same_behaviour_different_seed_different_behaviour) {
    Face a(42), b(42), c(43);
    bool differs = false;
    for (int i = 0; i < 600; i++) {
        a.update(1.0f / 60.0f); b.update(1.0f / 60.0f); c.update(1.0f / 60.0f);
        CHECK(a.shape().eye[0].cx == b.shape().eye[0].cx);
        differs = differs || a.shape().eye[0].cx != c.shape().eye[0].cx || a.blinkAmount() != c.blinkAmount();
    }
    CHECK(differs);
}

// ---- renderer ------------------------------------------------------------------------------------------
TEST(ellipse_fills_its_middle_leaves_the_outside_and_softens_the_edge) {
    std::vector<uint16_t> px(360 * 360, 0);
    Canvas c{px.data(), 360, 360};
    uint16_t white = rgb565(255, 255, 255);
    fillEllipse(c, 180, 180, 30, 20, white);
    CHECK(px[180 * 360 + 180] == white);
    CHECK(px[180 * 360 + 100] == 0);
    CHECK(px[120 * 360 + 180] == 0);
    int soft = 0;
    for (uint16_t p : px) soft += (p != 0 && p != white);
    CHECK(soft > 40);  // anti-aliased rim exists
}

TEST(nothing_is_drawn_outside_the_round_glass_or_the_buffer) {
    std::vector<uint16_t> px(360 * 360, 0);
    Canvas c{px.data(), 360, 360};
    fillEllipse(c, 5, 5, 40, 40, 0xFFFF);        // the square corner is outside the round screen
    CHECK(px[2 * 360 + 2] == 0);
    fillEllipse(c, 350, 350, 80, 80, 0xFFFF);    // runs off the buffer: must not crash
    fillEllipse(c, -100, -100, 10, 10, 0xFFFF);
    fillEllipse(c, 180, 180, 0.0f, 10.0f, 0xFFFF);  // degenerate radius is ignored
    CHECK(true);
}

TEST(a_whole_face_renders_eyes_and_a_mouth_in_the_right_places) {
    std::vector<uint16_t> px(360 * 360, 0x1234);
    Canvas c{px.data(), 360, 360};
    Face f(1);
    f.update(0.016f);
    FaceShape s = f.shape();
    renderFace(c, s);
    Palette pal;
    auto at = [&](float x, float y) { return px[static_cast<int>(y) * 360 + static_cast<int>(x)]; };
    CHECK(at(s.eye[0].cx, s.eye[0].cy) == pal.eye);
    CHECK(at(s.eye[1].cx, s.eye[1].cy) == pal.eye);
    CHECK(at(180, 30) == pal.background);  // cleared first (old 0x1234 is gone)
    int mouthPixels = 0;
    for (int y = static_cast<int>(s.mouth.cy) - 25; y < static_cast<int>(s.mouth.cy) + 30; y++)
        for (int x = 130; x < 230; x++) mouthPixels += (at(x, y) != pal.background);
    CHECK(mouthPixels > 200);
}

TEST(smile_and_frown_bend_in_opposite_directions) {
    auto lowestAt = [](float curve, bool centre) {
        std::vector<uint16_t> px(360 * 360, 0);
        Canvas c{px.data(), 360, 360};
        float cy = 260, hw = 46;
        strokeCurve(c, 180 - hw, cy, 180, cy + curve * 0.5f * hw * 2.0f, 180 + hw, cy, 7.0f, 0xFFFF);
        int x = centre ? 180 : 180 - 44, last = -1;
        for (int y = 200; y < 330; y++) if (px[y * 360 + x] != 0) last = y;
        return last;
    };
    // A smile (positive curve) dips in the middle relative to its corners: the lowest ink at the centre is lower.
    CHECK(lowestAt(1.0f, true) > lowestAt(1.0f, false));
    CHECK(lowestAt(-1.0f, true) < lowestAt(-1.0f, false));
}

// ---- calendar alerts -----------------------------------------------------------------------------------
static CalendarEvent ev(uint32_t id, int64_t start, uint16_t travel, const char* title = "Dentist") {
    CalendarEvent e; e.id = id; e.title = title; e.startEpoch = start; e.travelMinutes = travel; return e;
}

TEST(leave_by_is_start_minus_travel_minus_buffer) {
    CalendarEvent e = ev(1, 1'000'000, 20);
    CHECK(leaveByEpoch(e, 5) == 1'000'000 - 25 * 60);
    CHECK(leaveByEpoch(ev(2, 1'000'000, 0), 0) == 1'000'000);
}

TEST(alert_levels_step_up_as_time_passes) {
    CalendarEvent e = ev(1, 100'000, 20);  // leave by 100000 - 25*60 = 98500
    CHECK(levelFor(e, 98'500 - 16 * 60, 5) == AlertLevel::None);
    CHECK(levelFor(e, 98'500 - 15 * 60, 5) == AlertLevel::HeadsUp);
    CHECK(levelFor(e, 98'499, 5) == AlertLevel::HeadsUp);
    CHECK(levelFor(e, 98'500, 5) == AlertLevel::MoveNow);
    CHECK(levelFor(e, 99'999, 5) == AlertLevel::MoveNow);
    CHECK(levelFor(e, 100'000, 5) == AlertLevel::Late);
}

TEST(each_level_has_its_own_face) {
    CHECK(expressionFor(AlertLevel::None) == Expression::Neutral);
    CHECK(expressionFor(AlertLevel::HeadsUp) == Expression::Curious);
    CHECK(expressionFor(AlertLevel::MoveNow) == Expression::Alert);
    CHECK(expressionFor(AlertLevel::Late) == Expression::Sad);
}

TEST(queue_picks_the_most_urgent_then_the_earliest) {
    AlertQueue q(5);
    q.setEvents({ev(1, 100'000, 0, "A"), ev(2, 99'000, 0, "B"), ev(3, 500'000, 0, "C")});
    Alert a = q.current(98'900);  // B is at MoveNow (leave 98700), A is HeadsUp, C none
    CHECK(a.eventId == 2 && a.level == AlertLevel::MoveNow && a.title == "B");
    Alert quiet = q.current(0);
    CHECK(quiet.level == AlertLevel::None);
}

TEST(a_dismissed_alert_stays_quiet_until_the_next_level) {
    AlertQueue q(5);
    q.setEvents({ev(1, 100'000, 20)});  // leave by 98500
    Alert a = q.current(97'700);
    CHECK(a.level == AlertLevel::HeadsUp);
    q.dismiss(1, AlertLevel::HeadsUp);
    CHECK(q.current(97'900).level == AlertLevel::None);
    CHECK(q.current(98'500).level == AlertLevel::MoveNow);  // more urgent: speaks again
    q.dismiss(1, AlertLevel::MoveNow);
    CHECK(q.current(99'000).level == AlertLevel::None);
    CHECK(q.current(100'001).level == AlertLevel::Late);
}

TEST(old_events_are_dropped_after_a_grace_period) {
    AlertQueue q(5);
    q.setEvents({ev(1, 1000, 0), ev(2, 100'000, 0)});
    q.prune(1000 + 31 * 60, 30);
    CHECK(q.size() == 1);
}

// ---- glue ----------------------------------------------------------------------------------------------
TEST(the_mouth_is_hidden_while_the_dots_fly) {
    Face f(1);
    f.bounce(1.0f);
    f.update(0.016f);
    CHECK(!f.shape().mouth.visible);
    for (int i = 0; i < 120; i++) f.update(1.0f / 60.0f);
    CHECK(f.shape().mouth.visible);
}

TEST(screen_shows_the_alert_face_bounces_and_goes_quiet_when_dismissed) {
    std::vector<uint16_t> px(360 * 360);
    AlfredScreen screen(5, 5);
    screen.alerts().setEvents({ev(1, 100'000, 20, "Dentist")});  // leave by 98500
    uint32_t ms = 0;
    int64_t epoch = 90'000;
    CHECK(screen.tick(ms, epoch, px.data()) == AlertLevel::None);

    epoch = 98'600;  // time to move
    bool bounced = false;
    for (int i = 0; i < 90; i++) {
        ms += 16;
        CHECK(screen.tick(ms, epoch, px.data()) == AlertLevel::MoveNow);
        bounced = bounced || screen.face().isBouncing();
    }
    CHECK(bounced);
    CHECK(screen.face().expression() == Expression::Alert);

    screen.dismissCurrent(epoch);
    ms += 16;
    CHECK(screen.tick(ms, epoch, px.data()) == AlertLevel::None);
    CHECK(screen.face().expression() == Expression::Neutral);
}

TEST(screen_copes_with_the_millisecond_counter_wrapping_round) {
    std::vector<uint16_t> px(360 * 360);
    AlfredScreen screen(1);
    screen.tick(0xFFFFFFF0u, 0, px.data());
    screen.tick(0x00000010u, 0, px.data());  // 32 ms later, across the 32-bit rollover
    FaceShape s = screen.face().shape();
    CHECK(std::isfinite(s.eye[0].cx) && s.eye[0].rx > 1.0f);
}

int main() { return runAll(); }
