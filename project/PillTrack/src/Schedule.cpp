// Schedule.cpp — реализация правил расписания, отметок и запаса.
#include "Schedule.h"

#include <algorithm>

namespace Scheduler {

Date lastDay(const Course& c) {
    if (c.durationDays > 0) return c.start.addDays(c.durationDays - 1);
    return c.start.addDays(3650);
}

bool isActiveOn(const Course& c, const Date& day) {
    if (c.scheme == Scheme::AsNeeded || c.times.empty()) return false;
    if (day < c.start || lastDay(c) < day) return false;
    if (c.state == CourseState::Finished && c.finishedOn <= day) return false;
    if (c.state == CourseState::Paused && (c.pauseOpenEnded || day <= c.pausedUntil)) return false;
    switch (c.scheme) {
        case Scheme::Daily: return true;
        case Scheme::Weekdays: return (c.weekdayMask >> day.weekday()) & 1;
        case Scheme::EveryNDays: return c.everyN > 0 && c.start.daysUntil(day) % c.everyN == 0;
        default: return false;
    }
}

std::vector<int> timesOn(const Course& c, const Date& day) {
    if (!isActiveOn(c, day)) return {};
    std::vector<int> t = c.times;
    std::sort(t.begin(), t.end());
    return t;
}

}  // namespace Scheduler

namespace DoseRules {

bool canTake(DoseStatus s) { return s == DoseStatus::Pending || s == DoseStatus::Snoozed; }
bool canSkip(DoseStatus s) { return s == DoseStatus::Pending || s == DoseStatus::Snoozed; }
bool canSnooze(DoseStatus s) { return s == DoseStatus::Pending || s == DoseStatus::Snoozed; }
bool isSnoozeAllowed(int minutes) { return minutes == 10 || minutes == 30 || minutes == 60; }

bool canCorrect(const Dose& d, const DateTime& now) {
    if (d.status != DoseStatus::Taken && d.status != DoseStatus::Skipped) return false;
    long long age = now.stamp() - d.planned().stamp();
    return age >= 0 && age <= kCorrectionHours * 60;
}

bool isOverdue(const Dose& d, const DateTime& now, int autoSkipMinutes) {
    if (d.asNeeded || !canSkip(d.status)) return false;
    return now.stamp() >= d.planned().stamp() + autoSkipMinutes;
}

}  // namespace DoseRules

namespace StockRules {

int consumptionOn(const std::vector<const Course*>& courses, const Date& day) {
    int sum = 0;
    for (const Course* c : courses)
        sum += static_cast<int>(Scheduler::timesOn(*c, day).size()) * c->amount;
    return sum;
}

Date forecast(int stock, const std::vector<const Course*>& courses, const Date& today, bool& found) {
    found = false;
    int left = stock;
    Date day = today;
    for (int i = 0; i < 3 * 366; ++i, day = day.addDays(1)) {
        int need = consumptionOn(courses, day);
        if (need == 0) continue;
        if (left < need) {
            found = true;
            return day.addDays(-1);
        }
        left -= need;
    }
    return day;
}

bool needsPurchase(int stock, int buyAheadDays, const std::vector<const Course*>& courses,
                   const Date& today) {
    bool found = false;
    Date last = forecast(stock, courses, today, found);
    return found && today.daysUntil(last) < buyAheadDays;
}

}  // namespace StockRules
