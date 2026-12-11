// PillRepository.cpp — реализация активной модели PillTrack.
#include "PillRepository.h"
#include "Schedule.h"

#include <algorithm>

namespace {
Mark newMark(int courseId, const Date& day, int planned) {
    Mark k;
    k.courseId = courseId;
    k.date = day;
    k.plannedMinutes = planned;
    return k;
}
}  // namespace

void PillRepository::replaceAll(std::vector<Profile> p, std::vector<Medicine> m,
                                std::vector<Course> c, std::vector<Mark> marks, const Settings& s) {
    profiles_ = std::move(p);
    medicines_ = std::move(m);
    courses_ = std::move(c);
    marks_ = std::move(marks);
    settings_ = s;
    if (profiles_.empty()) profiles_.push_back({1, L"Я"});
    if (!profile(settings_.currentProfile)) settings_.currentProfile = profiles_.front().id;
    notify();
}

void PillRepository::setSettings(const Settings& s) {
    int cur = settings_.currentProfile;
    settings_ = s;
    settings_.currentProfile = cur;
    notify();
}

void PillRepository::notify() {
    for (IPillListener* l : listeners_) l->onDataChanged();
}

// --------------------------------------------------------------------------- профили

const Profile* PillRepository::profile(int id) const {
    for (const Profile& p : profiles_) if (p.id == id) return &p;
    return nullptr;
}

const Profile* PillRepository::currentProfile() const { return profile(settings_.currentProfile); }

bool PillRepository::setCurrentProfile(int id) {
    if (!profile(id)) return false;
    settings_.currentProfile = id;
    notify();
    return true;
}

int PillRepository::addProfile(const std::wstring& name) {
    std::wstring n = Validator::trim(name);
    if (static_cast<int>(profiles_.size()) >= kMaxProfiles || n.empty() || n.size() > 30) return 0;
    for (const Profile& p : profiles_) if (p.name == n) return 0;
    int id = 1;
    for (const Profile& p : profiles_) id = std::max(id, p.id + 1);
    profiles_.push_back({id, n});
    notify();
    return id;
}

bool PillRepository::renameProfile(int id, const std::wstring& name) {
    std::wstring n = Validator::trim(name);
    if (n.empty() || n.size() > 30) return false;
    for (Profile& p : profiles_) {
        if (p.id == id) {
            p.name = n;
            notify();
            return true;
        }
    }
    return false;
}

bool PillRepository::removeProfile(int id) {
    if (profiles_.size() <= 1 || !profile(id)) return false;
    std::vector<int> meds;
    for (const Medicine& m : medicines_) if (m.profileId == id) meds.push_back(m.id);
    std::vector<int> crs;
    for (const Course& c : courses_)
        if (std::find(meds.begin(), meds.end(), c.medicineId) != meds.end()) crs.push_back(c.id);
    auto inList = [](const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); };
    marks_.erase(std::remove_if(marks_.begin(), marks_.end(),
                                [&](const Mark& k) { return inList(crs, k.courseId); }), marks_.end());
    courses_.erase(std::remove_if(courses_.begin(), courses_.end(),
                                  [&](const Course& c) { return inList(crs, c.id); }), courses_.end());
    medicines_.erase(std::remove_if(medicines_.begin(), medicines_.end(),
                                    [&](const Medicine& m) { return m.profileId == id; }), medicines_.end());
    profiles_.erase(std::remove_if(profiles_.begin(), profiles_.end(),
                                   [&](const Profile& p) { return p.id == id; }), profiles_.end());
    if (settings_.currentProfile == id) settings_.currentProfile = profiles_.front().id;
    notify();
    return true;
}

// --------------------------------------------------------------------------- курсы

const Medicine* PillRepository::medicine(int id) const {
    for (const Medicine& m : medicines_) if (m.id == id) return &m;
    return nullptr;
}

Medicine* PillRepository::medicineMut(int id) {
    for (Medicine& m : medicines_) if (m.id == id) return &m;
    return nullptr;
}

const Course* PillRepository::course(int id) const {
    for (const Course& c : courses_) if (c.id == id) return &c;
    return nullptr;
}

Course* PillRepository::courseMut(int id) {
    for (Course& c : courses_) if (c.id == id) return &c;
    return nullptr;
}

const Course* PillRepository::courseOf(int medicineId) const {
    for (const Course& c : courses_) if (c.medicineId == medicineId) return &c;
    return nullptr;
}

std::vector<const Course*> PillRepository::profileCourses(int filter, const std::wstring& search) const {
    std::vector<const Course*> r;
    std::wstring q = search;
    for (wchar_t& ch : q) ch = towlower(ch);
    for (const Course& c : courses_) {
        const Medicine* m = medicine(c.medicineId);
        if (!m || m->profileId != settings_.currentProfile) continue;
        bool finished = c.state == CourseState::Finished;
        if ((filter == 0 && finished) || (filter == 1 && !finished)) continue;
        if (!q.empty()) {
            std::wstring name = m->name;
            for (wchar_t& ch : name) ch = towlower(ch);
            if (name.find(q) == std::wstring::npos) continue;
        }
        r.push_back(&c);
    }
    std::sort(r.begin(), r.end(), [this](const Course* a, const Course* b) {
        return medicine(a->medicineId)->name < medicine(b->medicineId)->name;
    });
    return r;
}

int PillRepository::addCourse(Medicine m, Course c) {
    int mid = 1, cid = 1;
    for (const Medicine& x : medicines_) mid = std::max(mid, x.id + 1);
    for (const Course& x : courses_) cid = std::max(cid, x.id + 1);
    m.id = mid;
    m.profileId = settings_.currentProfile;
    c.id = cid;
    c.medicineId = mid;
    c.state = CourseState::Active;
    medicines_.push_back(m);
    courses_.push_back(c);
    notify();
    return cid;
}

bool PillRepository::updateCourse(const Medicine& m, const Course& c) {
    Medicine* pm = medicineMut(m.id);
    Course* pc = courseMut(c.id);
    if (!pm || !pc) return false;
    int profileId = pm->profileId;
    *pm = m;
    pm->profileId = profileId;
    CourseState st = pc->state;
    Date paused = pc->pausedUntil, finished = pc->finishedOn;
    bool openEnded = pc->pauseOpenEnded;
    *pc = c;
    pc->state = st;
    pc->pausedUntil = paused;
    pc->pauseOpenEnded = openEnded;
    pc->finishedOn = finished;
    notify();
    return true;
}

bool PillRepository::finishCourse(int courseId, const Date& day) {
    Course* c = courseMut(courseId);
    if (!c || c->state == CourseState::Finished) return false;
    c->state = CourseState::Finished;
    c->finishedOn = day;
    notify();
    return true;
}

bool PillRepository::pauseCourse(int courseId, const Date& until, bool openEnded) {
    Course* c = courseMut(courseId);
    if (!c || c->state != CourseState::Active) return false;
    c->state = CourseState::Paused;
    c->pausedUntil = until;
    c->pauseOpenEnded = openEnded;
    notify();
    return true;
}

bool PillRepository::resumeCourse(int courseId) {
    Course* c = courseMut(courseId);
    if (!c || c->state != CourseState::Paused) return false;
    c->state = CourseState::Active;
    c->pauseOpenEnded = false;
    notify();
    return true;
}

// --------------------------------------------------------------------------- дозы

Mark* PillRepository::findMark(int courseId, const Date& day, int planned) {
    for (Mark& k : marks_)
        if (k.courseId == courseId && k.date == day && k.plannedMinutes == planned) return &k;
    return nullptr;
}

const Mark* PillRepository::findMark(int courseId, const Date& day, int planned) const {
    for (const Mark& k : marks_)
        if (k.courseId == courseId && k.date == day && k.plannedMinutes == planned) return &k;
    return nullptr;
}

bool PillRepository::isPlanned(const Course& c, const Date& day, int planned) const {
    std::vector<int> t = Scheduler::timesOn(c, day);
    return std::find(t.begin(), t.end(), planned) != t.end();
}

Dose PillRepository::makeDose(const Course& c, const Date& day, int planned) const {
    Dose d;
    d.course = &c;
    d.medicine = medicine(c.medicineId);
    d.date = day;
    d.plannedMinutes = planned;
    d.amount = c.amount;
    if (const Mark* k = findMark(c.id, day, planned)) {
        d.status = k->status;
        d.actual = k->actual;
        d.snoozeUntil = k->snoozeUntil;
    }
    return d;
}

std::vector<Dose> PillRepository::dosesOn(int profileId, const Date& day) const {
    std::vector<Dose> r;
    for (const Course& c : courses_) {
        const Medicine* m = medicine(c.medicineId);
        if (!m || m->profileId != profileId) continue;
        for (int t : Scheduler::timesOn(c, day)) r.push_back(makeDose(c, day, t));
        for (const Mark& k : marks_) {
            if (k.courseId != c.id || k.plannedMinutes >= 0 || k.date != day) continue;
            Dose d;
            d.course = &c;
            d.medicine = m;
            d.date = day;
            d.plannedMinutes = k.actual.minutes;
            d.status = DoseStatus::Taken;
            d.actual = k.actual;
            d.amount = k.amount;
            d.asNeeded = true;
            r.push_back(d);
        }
    }
    std::stable_sort(r.begin(), r.end(), [](const Dose& a, const Dose& b) {
        return a.plannedMinutes < b.plannedMinutes;
    });
    return r;
}

std::vector<Dose> PillRepository::todayDoses(const Date& day) const {
    return dosesOn(settings_.currentProfile, day);
}

void PillRepository::changeStock(int courseId, int delta) {
    const Course* c = course(courseId);
    if (!c) return;
    if (Medicine* m = medicineMut(c->medicineId)) m->stock = std::max(0, m->stock + delta);
}

bool PillRepository::markTaken(int courseId, const Date& day, int planned, const DateTime& now) {
    const Course* c = course(courseId);
    if (!c || !isPlanned(*c, day, planned)) return false;
    Dose d = makeDose(*c, day, planned);
    if (d.status == DoseStatus::Taken) return false;
    if (d.status == DoseStatus::Skipped && !DoseRules::canCorrect(d, now)) return false;
    Mark* k = findMark(courseId, day, planned);
    if (!k) {
        marks_.push_back(newMark(courseId, day, planned));
        k = &marks_.back();
    }
    k->status = DoseStatus::Taken;
    k->actual = now;
    k->automatic = false;
    changeStock(courseId, -c->amount);
    notify();
    return true;
}

bool PillRepository::markSkipped(int courseId, const Date& day, int planned, const DateTime& now,
                                 bool automatic) {
    const Course* c = course(courseId);
    if (!c || !isPlanned(*c, day, planned)) return false;
    Dose d = makeDose(*c, day, planned);
    if (d.status == DoseStatus::Skipped) return false;
    if (d.status == DoseStatus::Taken && !DoseRules::canCorrect(d, now)) return false;
    Mark* k = findMark(courseId, day, planned);
    if (!k) {
        marks_.push_back(newMark(courseId, day, planned));
        k = &marks_.back();
    }
    if (k->status == DoseStatus::Taken) changeStock(courseId, c->amount);   // исправление
    k->status = DoseStatus::Skipped;
    k->actual = now;
    k->automatic = automatic;
    if (!automatic) notify();
    return true;
}

bool PillRepository::snooze(int courseId, const Date& day, int planned, int minutes,
                            const DateTime& now) {
    const Course* c = course(courseId);
    if (!c || !isPlanned(*c, day, planned) || !DoseRules::isSnoozeAllowed(minutes)) return false;
    Dose d = makeDose(*c, day, planned);
    if (!DoseRules::canSnooze(d.status)) return false;
    Mark* k = findMark(courseId, day, planned);
    if (!k) {
        marks_.push_back(newMark(courseId, day, planned));
        k = &marks_.back();
    }
    k->status = DoseStatus::Snoozed;
    k->snoozeUntil = now.addMinutes(minutes);
    notify();
    return true;
}

bool PillRepository::addIntake(int courseId, int amount, const DateTime& when) {
    const Course* c = course(courseId);
    if (!c || c->scheme != Scheme::AsNeeded || amount <= 0 || c->state != CourseState::Active) return false;
    Mark k;
    k.courseId = courseId;
    k.date = when.date;
    k.plannedMinutes = -1;
    k.status = DoseStatus::Taken;
    k.actual = when;
    k.amount = amount;
    marks_.push_back(k);
    changeStock(courseId, -amount);
    notify();
    return true;
}

int PillRepository::applyAutoSkip(const DateTime& now) {
    int n = 0;
    for (const Profile& p : profiles_) {
        for (int back = 1; back >= 0; --back) {
            Date day = now.date.addDays(-back);
            for (const Dose& d : dosesOn(p.id, day)) {
                if (DoseRules::isOverdue(d, now, settings_.autoSkipMinutes)) {
                    DateTime at = d.planned().addMinutes(settings_.autoSkipMinutes);
                    if (markSkipped(d.course->id, d.date, d.plannedMinutes, at, true)) ++n;
                }
            }
        }
    }
    if (n > 0) notify();
    return n;
}

void PillRepository::adherence(int profileId, const Date& from, const Date& to, const DateTime& now,
                               int& taken, int& planned) const {
    taken = planned = 0;
    for (Date day = from; day <= to; day = day.addDays(1)) {
        for (const Dose& d : dosesOn(profileId, day)) {
            if (d.asNeeded || d.planned().stamp() > now.stamp()) continue;
            ++planned;
            if (d.status == DoseStatus::Taken) ++taken;
        }
    }
}

std::vector<Dose> PillRepository::dueDoses(const DateTime& now) const {
    std::vector<Dose> r;
    for (const Profile& p : profiles_) {
        for (const Dose& d : dosesOn(p.id, now.date)) {
            if (d.asNeeded) continue;
            long long t = d.planned().stamp(), n = now.stamp();
            bool pending = d.status == DoseStatus::Pending && t <= n && n < t + settings_.autoSkipMinutes;
            bool snoozed = d.status == DoseStatus::Snoozed && d.snoozeUntil.stamp() <= n;
            if (pending || snoozed) r.push_back(d);
        }
    }
    return r;
}

std::vector<Dose> PillRepository::missedSince(const DateTime& from, const DateTime& now) const {
    std::vector<Dose> r;
    for (const Profile& p : profiles_) {
        for (Date day = from.date; day <= now.date; day = day.addDays(1)) {
            for (const Dose& d : dosesOn(p.id, day)) {
                long long t = d.planned().stamp();
                if (!d.asNeeded && t >= from.stamp() && t < now.stamp() &&
                    (d.status == DoseStatus::Pending ||
                     (d.status == DoseStatus::Skipped && findMark(d.course->id, d.date, d.plannedMinutes)->automatic)))
                    r.push_back(d);
            }
        }
    }
    return r;
}

// --------------------------------------------------------------------------- запас

bool PillRepository::refill(int medicineId, int quarters) {
    Medicine* m = medicineMut(medicineId);
    if (!m || quarters <= 0 || quarters > 4000) return false;
    m->stock += quarters;
    notify();
    return true;
}

std::vector<const Course*> PillRepository::activeCoursesOf(int medicineId) const {
    std::vector<const Course*> r;
    for (const Course& c : courses_)
        if (c.medicineId == medicineId && c.state != CourseState::Finished) r.push_back(&c);
    return r;
}

bool PillRepository::forecast(int medicineId, const Date& today, Date& lastDay) const {
    const Medicine* m = medicine(medicineId);
    if (!m) return false;
    bool found = false;
    lastDay = StockRules::forecast(m->stock, activeCoursesOf(medicineId), today, found);
    return found;
}

bool PillRepository::needsPurchase(int medicineId, const Date& today) const {
    const Medicine* m = medicine(medicineId);
    return m && StockRules::needsPurchase(m->stock, m->buyAheadDays, activeCoursesOf(medicineId), today);
}
