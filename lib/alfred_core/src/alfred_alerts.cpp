#include "alfred_alerts.h"

#include <algorithm>

namespace alfred {

int64_t leaveByEpoch(const CalendarEvent& e, int bufferMinutes) {
    return e.startEpoch - static_cast<int64_t>(e.travelMinutes + bufferMinutes) * 60;
}

AlertLevel levelFor(const CalendarEvent& e, int64_t now, int bufferMinutes) {
    if (now >= e.startEpoch) return AlertLevel::Late;
    int64_t leave = leaveByEpoch(e, bufferMinutes);
    if (now >= leave) return AlertLevel::MoveNow;
    if (now >= leave - kHeadsUpMinutes * 60) return AlertLevel::HeadsUp;
    return AlertLevel::None;
}

Expression expressionFor(AlertLevel level) {
    switch (level) {
        case AlertLevel::HeadsUp: return Expression::Curious;
        case AlertLevel::MoveNow: return Expression::Alert;
        case AlertLevel::Late:    return Expression::Sad;
        default:                  return Expression::Neutral;
    }
}

void AlertQueue::setEvents(std::vector<CalendarEvent> events) { events_ = std::move(events); }

void AlertQueue::dismiss(uint32_t id, AlertLevel level) {
    for (Dismissed& d : dismissed_) {
        if (d.id == id) { d.level = std::max(d.level, level); return; }
    }
    dismissed_.push_back({id, level});
}

Alert AlertQueue::current(int64_t now) const {
    Alert best;
    for (const CalendarEvent& e : events_) {
        AlertLevel level = levelFor(e, now, buffer_);
        if (level == AlertLevel::None) continue;
        bool quiet = std::any_of(dismissed_.begin(), dismissed_.end(), [&](const Dismissed& d) { return d.id == e.id && d.level >= level; });
        if (quiet) continue;
        // Most urgent level wins; among equals, the event that starts first.
        bool better = level > best.level || (level == best.level && leaveByEpoch(e, buffer_) < best.leaveBy);
        if (better) best = {e.id, level, e.title, leaveByEpoch(e, buffer_)};
    }
    return best;
}

void AlertQueue::prune(int64_t now, int graceMinutes) {
    events_.erase(std::remove_if(events_.begin(), events_.end(), [&](const CalendarEvent& e) { return now > e.startEpoch + static_cast<int64_t>(graceMinutes) * 60; }), events_.end());
}

}  // namespace alfred
