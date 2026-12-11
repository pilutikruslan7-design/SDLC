// test_core.cpp — модульные тесты модели PillTrack (без графического интерфейса).
#include "DateTime.h"
#include "FileStorage.h"
#include "PillRepository.h"
#include "Schedule.h"

#include <windows.h>

#include <cstdio>

static int passed = 0, failed = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (cond) ++passed;                                                  \
        else { ++failed; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } \
    } while (0)

static Date D(int d, int m, int y) { Date r; r.day = d; r.month = m; r.year = y; return r; }

static Course dailyCourse(int id, std::vector<int> times, const Date& start, int duration = 0) {
    Course c;
    c.id = id; c.medicineId = id; c.scheme = Scheme::Daily; c.times = times;
    c.start = start; c.durationDays = duration; c.amount = 4;
    return c;
}

static void testDates() {
    CHECK(D(1, 1, 1970).serial() == 0);
    CHECK(D(1, 3, 2024).addDays(-1) == D(29, 2, 2024));
    CHECK(D(31, 12, 2026).addDays(1) == D(1, 1, 2027));
    CHECK(D(23, 11, 2026).weekday() == 0);            // понедельник
    CHECK(D(25, 12, 2026).weekday() == 4);            // пятница
    Date p;
    CHECK(Date::parse(L"29.02.2028", p) && p == D(29, 2, 2028));
    CHECK(!Date::parse(L"29.02.2027", p));
    CHECK(!Date::parse(L"5.13.2026", p));
    int m = 0;
    CHECK(TimeOfDay::parse(L"08:30", m) && m == 510);
    CHECK(!TimeOfDay::parse(L"24:00", m));
    CHECK(TimeOfDay::format(1260) == L"21:00");
    DateTime t{D(31, 12, 2026), 23 * 60 + 50};
    CHECK(t.addMinutes(20).date == D(1, 1, 2027) && t.addMinutes(20).minutes == 10);
}

static void testQuantity() {
    CHECK(Quantity::fromText(L"1") == 4);
    CHECK(Quantity::fromText(L"0,5") == 2);
    CHECK(Quantity::fromText(L"1.25") == 5);
    CHECK(Quantity::fromText(L"½") == 2);
    CHECK(Quantity::fromText(L"0,3") == -1);          // не кратно 0,25
    CHECK(Quantity::fromText(L"0") == -1);
    CHECK(Quantity::toText(2) == L"½");
    CHECK(Quantity::toText(6) == L"1½");
    CHECK(Quantity::toText(8) == L"2");
}

static void testScheduler() {
    Course c = dailyCourse(1, {20 * 60, 8 * 60}, D(27, 10, 2026), 7);
    CHECK(Scheduler::isActiveOn(c, D(27, 10, 2026)));
    CHECK(Scheduler::isActiveOn(c, D(2, 11, 2026)));
    CHECK(!Scheduler::isActiveOn(c, D(3, 11, 2026)));     // курс 7 дней
    CHECK(!Scheduler::isActiveOn(c, D(26, 10, 2026)));
    auto t = Scheduler::timesOn(c, D(28, 10, 2026));
    CHECK(t.size() == 2 && t[0] == 480 && t[1] == 1200);  // по возрастанию

    Course w = c;
    w.scheme = Scheme::Weekdays; w.weekdayMask = 0x15; w.durationDays = 0;   // пн, ср, пт
    CHECK(Scheduler::isActiveOn(w, D(30, 11, 2026)));     // понедельник
    CHECK(!Scheduler::isActiveOn(w, D(1, 12, 2026)));     // вторник

    Course n = c;
    n.scheme = Scheme::EveryNDays; n.everyN = 3; n.durationDays = 0;
    CHECK(Scheduler::isActiveOn(n, D(30, 10, 2026)));
    CHECK(!Scheduler::isActiveOn(n, D(31, 10, 2026)));

    Course a = c;
    a.scheme = Scheme::AsNeeded;
    CHECK(!Scheduler::isActiveOn(a, D(28, 10, 2026)));

    Course p = c;
    p.state = CourseState::Paused; p.pausedUntil = D(29, 10, 2026);
    CHECK(!Scheduler::isActiveOn(p, D(29, 10, 2026)));
    CHECK(Scheduler::isActiveOn(p, D(30, 10, 2026)));

    Course f = c;
    f.state = CourseState::Finished; f.finishedOn = D(29, 10, 2026);
    CHECK(Scheduler::isActiveOn(f, D(28, 10, 2026)));
    CHECK(!Scheduler::isActiveOn(f, D(29, 10, 2026)));
}

static void testDoseRules() {
    Course c = dailyCourse(1, {480}, D(1, 12, 2026));
    Dose d;
    d.course = &c; d.date = D(1, 12, 2026); d.plannedMinutes = 480;
    CHECK(DoseRules::canTake(DoseStatus::Pending) && DoseRules::canTake(DoseStatus::Snoozed));
    CHECK(!DoseRules::canTake(DoseStatus::Taken));
    CHECK(DoseRules::isSnoozeAllowed(30) && !DoseRules::isSnoozeAllowed(15));
    CHECK(!DoseRules::isOverdue(d, DateTime{d.date, 480 + 119}, 120));
    CHECK(DoseRules::isOverdue(d, DateTime{d.date, 480 + 120}, 120));
    d.status = DoseStatus::Taken;
    CHECK(DoseRules::canCorrect(d, DateTime{D(2, 12, 2026), 480}));      // ровно 24 ч
    CHECK(!DoseRules::canCorrect(d, DateTime{D(2, 12, 2026), 481}));
}

static void testStock() {
    Course c = dailyCourse(1, {480, 1200}, D(1, 12, 2026));      // 2 таб. в день
    std::vector<const Course*> v = {&c};
    bool found = false;
    Date last = StockRules::forecast(10 * 4, v, D(1, 12, 2026), found);
    CHECK(found && last == D(5, 12, 2026));                      // 10 таб. на 5 дней
    CHECK(StockRules::needsPurchase(10 * 4, 5, v, D(1, 12, 2026)));
    CHECK(!StockRules::needsPurchase(40 * 4, 5, v, D(1, 12, 2026)));
    Course a = c;
    a.scheme = Scheme::AsNeeded;
    std::vector<const Course*> va = {&a};
    StockRules::forecast(4, va, D(1, 12, 2026), found);
    CHECK(!found);
}

static void testRepository() {
    PillRepository repo;
    Date today = D(1, 12, 2026);
    FileStorage::fillDemo(repo, today);
    CHECK(repo.profiles().size() == 2);
    auto doses = repo.todayDoses(today);
    CHECK(!doses.empty() && doses.front().plannedMinutes <= doses.back().plannedMinutes);

    int amox = 2;                                   // Амоксициллин: 08:00 (принято), 14:00, 20:00
    DateTime now{today, 14 * 60 + 5};
    int stock = repo.medicine(amox)->stock;
    CHECK(repo.markTaken(amox, today, 14 * 60, now));
    CHECK(repo.medicine(amox)->stock == stock - 4);
    CHECK(!repo.markTaken(amox, today, 14 * 60, now));          // повторная отметка
    CHECK(repo.markSkipped(amox, today, 14 * 60, now));          // исправление в течение 24 ч
    CHECK(repo.medicine(amox)->stock == stock);
    CHECK(!repo.markTaken(amox, today, 15 * 60, now));          // нет такой дозы
    CHECK(repo.snooze(amox, today, 20 * 60, 30, DateTime{today, 20 * 60}));
    CHECK(!repo.snooze(amox, today, 20 * 60, 15, DateTime{today, 20 * 60}));

    auto due = repo.dueDoses(DateTime{today, 20 * 60 + 5});
    bool hasMetformin = false, hasAmoxSnoozed = false;
    for (const Dose& d : due) {
        if (d.course->id == 1 && d.plannedMinutes == 20 * 60) hasMetformin = true;
        if (d.course->id == amox && d.plannedMinutes == 20 * 60) hasAmoxSnoozed = true;
    }
    CHECK(hasMetformin && !hasAmoxSnoozed);                     // отложенная доза ждёт 20:30
    bool amoxDue = false;
    for (const Dose& d : repo.dueDoses(DateTime{today, 20 * 60 + 30}))
        if (d.course->id == amox && d.plannedMinutes == 20 * 60) amoxDue = true;
    CHECK(amoxDue);
    int wt = 0, wp = 0;
    repo.adherence(1, today, today, DateTime{today, 8 * 60 + 30}, wt, wp);
    CHECK(wp >= 2 && wt == 2);                                   // в 08:30 принято 2 дозы из 08:00
    int skipped = repo.applyAutoSkip(DateTime{today, 23 * 59});
    CHECK(skipped >= 1);

    int ibu = 5;
    CHECK(repo.addIntake(ibu, 4, DateTime{today, 13 * 60}));
    CHECK(!repo.addIntake(amox, 4, DateTime{today, 13 * 60}));  // не «по необходимости»

    CHECK(repo.pauseCourse(1, today.addDays(2), false));
    CHECK(repo.todayDoses(today.addDays(1)).size() < repo.todayDoses(today.addDays(3)).size());
    CHECK(repo.resumeCourse(1));
    CHECK(repo.finishCourse(1, today.addDays(1)));
    CHECK(!repo.finishCourse(1, today.addDays(1)));

    CHECK(repo.addProfile(L"Папа") > 0);
    CHECK(repo.addProfile(L"Сын") > 0);
    CHECK(repo.addProfile(L"Дочь") > 0);
    CHECK(repo.addProfile(L"Бабушка") == 0);                   // не более 5 профилей
    CHECK(repo.removeProfile(2));
    CHECK(repo.medicine(15) == nullptr && repo.medicine(6) != nullptr);                         // данные профиля удалены
}

static void testStorage() {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring dir = std::wstring(tmp) + L"PillTrackTest";
    FileStorage st(dir);
    PillRepository a;
    Date today = D(1, 12, 2026);
    FileStorage::fillDemo(a, today);
    a.markTaken(2, today, 14 * 60, DateTime{today, 14 * 60 + 2});
    CHECK(st.save(a));
    PillRepository b;
    CHECK(st.load(b));
    CHECK(b.medicines().size() == a.medicines().size());
    CHECK(b.courses().size() == a.courses().size() && b.courses()[1].times.size() == 3);
    CHECK(b.marks().size() == a.marks().size());
    CHECK(b.medicine(2)->stock == a.medicine(2)->stock);
    auto f = FileStorage::split(L"1;Я;;x");
    CHECK(f.size() == 4 && f[2].empty());
}

int main() {
    testDates();
    testQuantity();
    testScheduler();
    testDoseRules();
    testStock();
    testRepository();
    testStorage();
    std::printf("passed: %d, failed: %d\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
