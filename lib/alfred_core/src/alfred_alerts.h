#pragma once
// Calendar alerts: when should Alfred tell you to move? Pure rules, no clock or network inside.
#include <cstdint>
#include <string>
#include <vector>

#include "alfred_face.h"

namespace alfred {

struct CalendarEvent {
    uint32_t id = 0;
    std::string title;
    int64_t startEpoch = 0;     // seconds since 1970 (UTC)
    uint16_t travelMinutes = 0; // how long it takes to get there
};

/** Later is more urgent; the order is used to pick the most urgent alert. */
enum class AlertLevel : uint8_t { None = 0, HeadsUp = 1, MoveNow = 2, Late = 3 };

constexpr int kHeadsUpMinutes = 15;  // a gentle nudge this long before you must leave

/** The time you must leave: start minus travel minus a safety buffer. */
int64_t leaveByEpoch(const CalendarEvent& e, int bufferMinutes);

AlertLevel levelFor(const CalendarEvent& e, int64_t nowEpoch, int bufferMinutes);

/** How Alfred looks for each level. */
Expression expressionFor(AlertLevel level);

struct Alert {
    uint32_t eventId = 0;
    AlertLevel level = AlertLevel::None;
    std::string title;
    int64_t leaveBy = 0;
};

/**
 * Keeps events and says which alert to show now. Each (event, level) is announced once: after the
 * user dismisses it, it stays quiet until the next, more urgent level is reached.
 */
class AlertQueue {
public:
    explicit AlertQueue(int bufferMinutes = 5) : buffer_(bufferMinutes) {}
    void setEvents(std::vector<CalendarEvent> events);  // replaces the list (for example after a sync)
    Alert current(int64_t nowEpoch) const;             // most urgent undismissed alert, or level None
    void dismiss(uint32_t eventId, AlertLevel level);
    /** Drops events that started more than `graceMinutes` ago. */
    void prune(int64_t nowEpoch, int graceMinutes = 30);
    size_t size() const { return events_.size(); }

private:
    struct Dismissed { uint32_t id; AlertLevel level; };
    int buffer_;
    std::vector<CalendarEvent> events_;
    std::vector<Dismissed> dismissed_;
};

}  // namespace alfred
