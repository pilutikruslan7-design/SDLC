// Models.h — сущности предметной области PillTrack: профиль, препарат, курс, отметка.
#pragma once

#include "DateTime.h"

#include <string>
#include <vector>

// Форма выпуска препарата (REQ-FUNC-001).
enum class MedForm { Tablet, Capsule, Drops, Powder, Other };

// Схема приёма (REQ-FUNC-002).
enum class Scheme { Daily, Weekdays, EveryNDays, AsNeeded };

// Указание к приёму.
enum class Instruction { BeforeMeal, AfterMeal, WithMeal, Any, Evening };

// Состояние курса: активен, на паузе (REQ-FUNC-022), завершён (REQ-FUNC-003).
enum class CourseState { Active, Paused, Finished };

// Отметка дозы (глоссарий SRS).
enum class DoseStatus { Pending, Snoozed, Taken, Skipped };

std::wstring formName(MedForm f);
std::wstring unitName(MedForm f);          // «таб.», «капс.» …
std::wstring schemeName(Scheme s);
std::wstring instructionName(Instruction i);
std::wstring courseStateName(CourseState s);
std::wstring statusName(DoseStatus s);

struct Profile {
    int id = 0;
    std::wstring name;
};

struct Medicine {
    int id = 0;
    int profileId = 0;
    std::wstring name;            // 1–100 символов, обязательно
    MedForm form = MedForm::Tablet;
    std::wstring dosage;          // до 30 символов, например «500 мг»
    int stock = 0;                // запас в четвертях единицы учёта
    int buyAheadDays = 5;         // напомнить о покупке за N дней (1–14)

    std::wstring title() const { return dosage.empty() ? name : name + L" " + dosage; }
};

struct Course {
    int id = 0;
    int medicineId = 0;
    Scheme scheme = Scheme::Daily;
    int weekdayMask = 0;          // бит 0 — понедельник … бит 6 — воскресенье
    int everyN = 2;               // для схемы «каждые N дней», 2–30
    std::vector<int> times;       // время приёма, минуты от полуночи (1–6 значений)
    int amount = 4;               // количество на приём в четвертях (4 = 1 единица)
    Instruction instruction = Instruction::AfterMeal;
    Date start;
    int durationDays = 0;         // 0 — бессрочно
    CourseState state = CourseState::Active;
    Date pausedUntil;             // при паузе: последний день паузы
    bool pauseOpenEnded = false;  // пауза до ручного возобновления
    Date finishedOn;              // дата досрочного завершения
    std::wstring note;

    std::wstring timesText() const;
    std::wstring periodText() const;   // «бессрочно», «27.10–02.11», «пауза до 05.11»
};

// Отметка о дозе в журнале. Для разового приёма plannedMinutes = -1.
struct Mark {
    int courseId = 0;
    Date date;                    // дата плановой дозы
    int plannedMinutes = 0;
    DoseStatus status = DoseStatus::Pending;
    DateTime actual;              // фактическое время отметки
    DateTime snoozeUntil;         // до какого момента отложено
    int amount = 0;               // количество для разового приёма, в четвертях
    bool automatic = false;       // пропуск отмечен автоматически
};

// Доза для отображения: плановая доза курса с текущей отметкой.
struct Dose {
    const Course* course = nullptr;
    const Medicine* medicine = nullptr;
    Date date;
    int plannedMinutes = 0;
    DoseStatus status = DoseStatus::Pending;
    DateTime actual;
    DateTime snoozeUntil;
    int amount = 0;
    bool asNeeded = false;

    DateTime planned() const { return DateTime{date, plannedMinutes}; }
};

// Проверка полей формы курса (REQ-FUNC-001, REQ-FUNC-002).
namespace Validator {
std::wstring trim(const std::wstring& s);
bool isValidName(const std::wstring& s);       // 1–100 символов
bool isValidDosage(const std::wstring& s);     // до 30 символов
}
