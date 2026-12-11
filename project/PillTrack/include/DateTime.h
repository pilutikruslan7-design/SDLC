// DateTime.h — календарные даты, время суток и количество с шагом 0,25.
// Модуль не зависит от Windows и используется моделью и тестами.
#pragma once

#include <string>

// Календарная дата (григорианский календарь).
struct Date {
    int year = 2000;
    int month = 1;
    int day = 1;

    // Номер дня от 01.01.1970 — для сравнения и вычитания дат.
    int serial() const;
    static Date fromSerial(int serial);

    Date addDays(int n) const { return fromSerial(serial() + n); }
    int daysUntil(const Date& other) const { return other.serial() - serial(); }
    // День недели: 0 — понедельник, …, 6 — воскресенье.
    int weekday() const;

    bool operator==(const Date& o) const { return serial() == o.serial(); }
    bool operator!=(const Date& o) const { return !(*this == o); }
    bool operator<(const Date& o) const { return serial() < o.serial(); }
    bool operator<=(const Date& o) const { return serial() <= o.serial(); }

    std::wstring toString() const;        // ДД.ММ.ГГГГ
    std::wstring shortString() const;     // ДД.ММ
    // Разбор строки ДД.ММ.ГГГГ; возвращает false при неверной дате.
    static bool parse(const std::wstring& s, Date& out);
    static bool isValid(int y, int m, int d);
};

// Момент времени: дата и минуты от начала суток (местное время).
struct DateTime {
    Date date;
    int minutes = 0;

    // Минуты от 01.01.1970 00:00 — для сравнения моментов.
    long long stamp() const { return static_cast<long long>(date.serial()) * 1440 + minutes; }
    static DateTime fromStamp(long long stamp);
    DateTime addMinutes(int n) const { return fromStamp(stamp() + n); }
};

namespace TimeOfDay {
std::wstring format(int minutes);                 // ЧЧ:ММ
bool parse(const std::wstring& s, int& minutes);  // ЧЧ:ММ, 00:00–23:59
}

// Количество препарата хранится в четвертях единицы (0,25 → 1).
namespace Quantity {
int fromText(const std::wstring& s);          // «1,5», «1.25», «½» → четверти; -1 при ошибке
std::wstring toText(int quarters);            // 2 → «½», 6 → «1½», 4 → «1»
}

const wchar_t* weekdayName(int weekday);      // «понедельник»
const wchar_t* weekdayShort(int weekday);     // «пн»
