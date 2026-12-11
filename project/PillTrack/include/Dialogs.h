// Dialogs.h — диалоговые окна: форма курса приёма, пауза курса, разовый приём.
#pragma once

#include "Models.h"
#include "PillRepository.h"
#include "Theme.h"

#include <vector>

// Добавление и изменение препарата с курсом приёма (REQ-FUNC-001, 002, 003; рисунок 5 SRS).
class CourseDialog : public ModalDialog {
public:
    CourseDialog(Medicine& m, Course& c, const Date& today) : m_(m), c_(c), today_(today) {}
    bool show(HWND owner, bool isNew);

protected:
    void onCreate() override;
    void onCommand(int id, int code) override;

private:
    bool validateAndSave();
    void updateSchemeFields();
    void updateHint();
    Medicine& m_;
    Course& c_;
    Date today_;
    HWND name_ = nullptr, form_ = nullptr, dosage_ = nullptr, scheme_ = nullptr, amount_ = nullptr,
         instruction_ = nullptr, everyN_ = nullptr, start_ = nullptr, duration_ = nullptr,
         stock_ = nullptr, buyAhead_ = nullptr, note_ = nullptr, hint_ = nullptr;
    HWND days_[7] = {};
    HWND times_[6] = {};
};

// Приостановка курса: до даты или до ручного возобновления (REQ-FUNC-022).
class PauseDialog : public ModalDialog {
public:
    explicit PauseDialog(const Date& today) : until_(today.addDays(7)), today_(today) {}
    bool show(HWND owner, const std::wstring& medicineTitle);
    Date until() const { return until_; }
    bool openEnded() const { return openEnded_; }

protected:
    void onCreate() override;
    void onCommand(int id, int code) override;

private:
    Date until_, today_;
    bool openEnded_ = false;
    std::wstring title_;
    HWND date_ = nullptr, open_ = nullptr;
};

// Разовый приём препарата «по необходимости» (REQ-FUNC-019).
class IntakeDialog : public ModalDialog {
public:
    IntakeDialog(std::vector<std::pair<int, std::wstring>> courses, const DateTime& now)
        : courses_(std::move(courses)), when_(now) {}
    bool show(HWND owner);
    int courseId() const { return courseId_; }
    int amount() const { return amount_; }
    DateTime when() const { return when_; }

protected:
    void onCreate() override;
    void onCommand(int id, int code) override;

private:
    std::vector<std::pair<int, std::wstring>> courses_;
    DateTime when_;
    int courseId_ = 0, amount_ = 4;
    HWND list_ = nullptr, qty_ = nullptr, time_ = nullptr;
};

// Окно напоминания о приёме (REQ-FUNC-005…008; рисунок 6 SRS). Дозы одного профиля
// с одинаковым плановым временем показываются в одном окне списком.
class ReminderDialog : public ModalDialog {
public:
    enum class Result { Taken, Snooze, Skip, Later };
    ReminderDialog(std::vector<Dose> doses, const std::wstring& profileName, int autoSkipMinutes)
        : doses_(std::move(doses)), profile_(profileName), autoSkip_(autoSkipMinutes) {}
    Result show(HWND owner);
    int snoozeMinutes() const { return snooze_; }

protected:
    void onCreate() override;
    void onCommand(int id, int code) override;

private:
    std::vector<Dose> doses_;
    std::wstring profile_;
    int autoSkip_;
    Result result_ = Result::Later;
    int snooze_ = 10;
    HWND snoozeBox_ = nullptr;
};

// Управление профилями: добавление, переименование, удаление (REQ-FUNC-018).
class ProfilesDialog : public ModalDialog {
public:
    explicit ProfilesDialog(PillRepository& repo) : repo_(repo) {}
    void show(HWND owner);

protected:
    void onCreate() override;
    void onCommand(int id, int code) override;

private:
    void refresh();
    int selectedId() const;
    PillRepository& repo_;
    HWND list_ = nullptr, name_ = nullptr, count_ = nullptr;
};

// Пополнение запаса препарата (REQ-FUNC-011).
class RefillDialog : public ModalDialog {
public:
    explicit RefillDialog(const Medicine& m) : m_(m) {}
    bool show(HWND owner);
    int quarters() const { return quarters_; }

protected:
    void onCreate() override;
    void onCommand(int id, int code) override;

private:
    Medicine m_;
    int quarters_ = 0;
    HWND qty_ = nullptr;
};
