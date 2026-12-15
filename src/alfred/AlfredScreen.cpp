#include "AlfredScreen.h"

using namespace alfred;

void AlfredScreen::dismissCurrent(int64_t nowEpoch) {
    Alert a = alerts_.current(nowEpoch);
    if (a.level != AlertLevel::None) alerts_.dismiss(a.eventId, a.level);
}

AlertLevel AlfredScreen::tick(uint32_t nowMs, int64_t nowEpoch, uint16_t* buffer) {
    float dt = started_ ? static_cast<float>(nowMs - lastMs_) / 1000.0f : 0.0f;  // unsigned maths copes with the millis() rollover
    lastMs_ = nowMs;
    started_ = true;

    Alert a = alerts_.current(nowEpoch);
    face_.setExpression(expressionFor(a.level));
    if (a.level != shown_.level || a.eventId != shown_.eventId) {
        untilNextAttention_ = 0;  // a new or more urgent alert: get attention straight away
        if (a.level == AlertLevel::None) face_.lookAt(0, 0);
    }
    shown_ = a;

    // While something needs doing, bounce the dots now and then to catch the eye (more often when it is more urgent).
    if (a.level >= AlertLevel::MoveNow) {
        untilNextAttention_ -= dt;
        if (untilNextAttention_ <= 0 && !face_.isBouncing()) {
            face_.bounce(1.2f);
            untilNextAttention_ = a.level == AlertLevel::Late ? 8.0f : 15.0f;
        }
    }

    face_.update(dt);
    Canvas canvas{buffer, 360, 360};
    renderFace(canvas, face_.shape());
    return a.level;
}
