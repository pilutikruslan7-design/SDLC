// Schedule.h — правила расписания, отметок дозы и учёта запаса (без состояния).
#pragma once

#include "Models.h"

#include <vector>

// Расписание: в какие дни и в какое время курс назначает дозы (REQ-FUNC-002, 004, 022).
namespace Scheduler {
// Назначает ли курс дозы в указанный день.
bool isActiveOn(const Course& c, const Date& day);
// Плановое время доз курса в указанный день (пусто, если день не активен).
std::vector<int> timesOn(const Course& c, const Date& day);
// Последний день курса (для курса с длительностью), иначе start + 3650.
Date lastDay(const Course& c);
}

// Правила отметок дозы — переходы диаграммы состояний дозы (REQ-FUNC-006…009).
namespace DoseRules {
const int kCorrectionHours = 24;      // исправление отметки в течение 24 ч
const int kRepeatMinutes = 10;        // повтор напоминания без отметки
const int kMaxRepeats = 3;

bool canTake(DoseStatus s);           // ожидает или отложено
bool canSkip(DoseStatus s);
bool canSnooze(DoseStatus s);
bool isSnoozeAllowed(int minutes);    // 10, 30 или 60 мин
// Можно ли исправить уже поставленную отметку в момент now.
bool canCorrect(const Dose& d, const DateTime& now);
// Нужно ли автоматически отметить дозу пропущенной в момент now.
bool isOverdue(const Dose& d, const DateTime& now, int autoSkipMinutes);
}

// Учёт запаса и прогноз его окончания (REQ-FUNC-010, 012, 013).
namespace StockRules {
// Расход препарата в четвертях на указанный день по всем его активным курсам.
int consumptionOn(const std::vector<const Course*>& courses, const Date& day);
// Дата, до которой хватит запаса (последний обеспеченный день).
// found = false, если расхода нет (по необходимости) или запаса хватает на 3 года.
Date forecast(int stock, const std::vector<const Course*>& courses, const Date& today, bool& found);
// Нужно ли напомнить о покупке: запаса хватит меньше чем на buyAheadDays дней.
bool needsPurchase(int stock, int buyAheadDays, const std::vector<const Course*>& courses,
                   const Date& today);
}
