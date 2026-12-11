// Models.cpp — названия перечислений и описания курса.
#include "Models.h"

std::wstring formName(MedForm f) {
    switch (f) {
        case MedForm::Tablet: return L"Таблетка";
        case MedForm::Capsule: return L"Капсула";
        case MedForm::Drops: return L"Капли";
        case MedForm::Powder: return L"Порошок";
        default: return L"Другое";
    }
}

std::wstring unitName(MedForm f) {
    switch (f) {
        case MedForm::Tablet: return L"таб.";
        case MedForm::Capsule: return L"капс.";
        case MedForm::Drops: return L"кап.";
        case MedForm::Powder: return L"пак.";
        default: return L"шт.";
    }
}

std::wstring schemeName(Scheme s) {
    switch (s) {
        case Scheme::Daily: return L"Ежедневно";
        case Scheme::Weekdays: return L"По дням недели";
        case Scheme::EveryNDays: return L"Каждые N дней";
        default: return L"По необходимости";
    }
}

std::wstring instructionName(Instruction i) {
    switch (i) {
        case Instruction::BeforeMeal: return L"до еды";
        case Instruction::AfterMeal: return L"после еды";
        case Instruction::WithMeal: return L"во время еды";
        case Instruction::Evening: return L"вечером";
        default: return L"независимо от еды";
    }
}

std::wstring courseStateName(CourseState s) {
    switch (s) {
        case CourseState::Active: return L"Активен";
        case CourseState::Paused: return L"На паузе";
        default: return L"Завершён";
    }
}

std::wstring statusName(DoseStatus s) {
    switch (s) {
        case DoseStatus::Pending: return L"ожидает";
        case DoseStatus::Snoozed: return L"отложено";
        case DoseStatus::Taken: return L"принято";
        default: return L"пропущено";
    }
}

std::wstring Course::timesText() const {
    if (scheme == Scheme::AsNeeded || times.empty()) return L"—";
    std::wstring r;
    for (size_t i = 0; i < times.size(); ++i) {
        if (i) r += L", ";
        r += TimeOfDay::format(times[i]);
    }
    return r;
}

std::wstring Course::periodText() const {
    if (state == CourseState::Finished) return L"завершён " + finishedOn.shortString();
    if (state == CourseState::Paused)
        return pauseOpenEnded ? L"пауза" : L"пауза до " + pausedUntil.shortString();
    if (scheme == Scheme::AsNeeded) return L"—";
    if (durationDays <= 0) return L"бессрочно";
    return start.shortString() + L"–" + start.addDays(durationDays - 1).shortString();
}

namespace Validator {
std::wstring trim(const std::wstring& s) {
    size_t b = s.find_first_not_of(L" \t\r\n");
    if (b == std::wstring::npos) return L"";
    size_t e = s.find_last_not_of(L" \t\r\n");
    return s.substr(b, e - b + 1);
}

bool isValidName(const std::wstring& s) {
    std::wstring t = trim(s);
    return !t.empty() && t.size() <= 100 && t.find(L';') == std::wstring::npos;
}

bool isValidDosage(const std::wstring& s) {
    return s.size() <= 30 && s.find(L';') == std::wstring::npos;
}
}  // namespace Validator
