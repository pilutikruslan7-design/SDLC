// PillRepository.h — активная модель: профили, препараты, курсы и журнал отметок.
// Изменения сообщаются наблюдателям через интерфейс IPillListener (ADR-0003).
#pragma once

#include "Models.h"

#include <vector>

class IPillListener {
public:
    virtual ~IPillListener() = default;
    virtual void onDataChanged() = 0;
};

// Настройки приложения, хранящиеся вместе с данными.
struct Settings {
    int autoSkipMinutes = 120;    // автоматическая отметка «пропущено» (REQ-FUNC-008)
    bool autostart = false;       // запуск вместе с Windows (REQ-FUNC-017)
    bool largeFont = false;       // крупный шрифт (REQ-FUNC-024)
    int currentProfile = 1;
    long long lastSeen = 0;       // время последней работы приложения (REQ-FUNC-021)
};

class PillRepository {
public:
    static const int kMaxProfiles = 5;

    void addListener(IPillListener* l) { listeners_.push_back(l); }

    // Загрузка данных целиком (из хранилища или демонстрационный набор).
    void replaceAll(std::vector<Profile> p, std::vector<Medicine> m, std::vector<Course> c,
                    std::vector<Mark> marks, const Settings& s);

    const std::vector<Profile>& profiles() const { return profiles_; }
    const std::vector<Medicine>& medicines() const { return medicines_; }
    const std::vector<Course>& courses() const { return courses_; }
    const std::vector<Mark>& marks() const { return marks_; }
    const Settings& settings() const { return settings_; }
    void setSettings(const Settings& s);

    // Профили (REQ-FUNC-018).
    const Profile* currentProfile() const;
    const Profile* profile(int id) const;
    bool setCurrentProfile(int id);
    int addProfile(const std::wstring& name);          // 0 — если уже 5 профилей
    bool renameProfile(int id, const std::wstring& name);
    bool removeProfile(int id);                         // нельзя удалить последний профиль

    // Препараты и курсы (REQ-FUNC-001…003, 022).
    const Medicine* medicine(int id) const;
    const Course* course(int id) const;
    const Course* courseOf(int medicineId) const;
    // Курсы текущего профиля; filter: 0 — активные и на паузе, 1 — завершённые, 2 — все.
    std::vector<const Course*> profileCourses(int filter, const std::wstring& search) const;
    int addCourse(Medicine m, Course c);                // возвращает id курса
    bool updateCourse(const Medicine& m, const Course& c);
    bool finishCourse(int courseId, const Date& day);
    bool pauseCourse(int courseId, const Date& until, bool openEnded);
    bool resumeCourse(int courseId);

    // Дозы профиля на день: плановые и разовые приёмы, по времени (REQ-FUNC-004).
    std::vector<Dose> dosesOn(int profileId, const Date& day) const;
    std::vector<Dose> todayDoses(const Date& day) const;

    // Отметки (REQ-FUNC-006…009, 019). Возвращают false, если переход недопустим.
    bool markTaken(int courseId, const Date& day, int planned, const DateTime& now);
    bool markSkipped(int courseId, const Date& day, int planned, const DateTime& now,
                     bool automatic = false);
    bool snooze(int courseId, const Date& day, int planned, int minutes, const DateTime& now);
    bool addIntake(int courseId, int amount, const DateTime& when);
    // Автоматическая отметка просроченных доз всех профилей; возвращает число отметок.
    int applyAutoSkip(const DateTime& now);
    // Дозы всех профилей, о которых пора напомнить: время наступило или истекла отсрочка (REQ-FUNC-005).
    std::vector<Dose> dueDoses(const DateTime& now) const;
    void setLastSeen(long long stamp) { settings_.lastSeen = stamp; }
    // Соблюдение курса профиля за период: принятые и плановые дозы, время которых уже наступило (REQ-FUNC-004).
    void adherence(int profileId, const Date& from, const Date& to, const DateTime& now, int& taken,
                   int& planned) const;
    // Дозы за последние сутки, о которых не было напоминания (REQ-FUNC-021).
    std::vector<Dose> missedSince(const DateTime& from, const DateTime& now) const;

    // Запас (REQ-FUNC-010…013).
    bool refill(int medicineId, int quarters);
    bool forecast(int medicineId, const Date& today, Date& lastDay) const;
    bool needsPurchase(int medicineId, const Date& today) const;

private:
    Mark* findMark(int courseId, const Date& day, int planned);
    const Mark* findMark(int courseId, const Date& day, int planned) const;
    Dose makeDose(const Course& c, const Date& day, int planned) const;
    bool isPlanned(const Course& c, const Date& day, int planned) const;
    std::vector<const Course*> activeCoursesOf(int medicineId) const;
    Medicine* medicineMut(int id);
    Course* courseMut(int id);
    void changeStock(int courseId, int delta);
    void notify();

    std::vector<Profile> profiles_;
    std::vector<Medicine> medicines_;
    std::vector<Course> courses_;
    std::vector<Mark> marks_;
    Settings settings_;
    std::vector<IPillListener*> listeners_;
};
