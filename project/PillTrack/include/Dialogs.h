// Dialogs.h — диалоговые окна: форма курса приёма, пауза курса, разовый приём.
#pragma once

#include "Models.h"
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
