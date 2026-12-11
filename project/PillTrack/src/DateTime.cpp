// DateTime.cpp — арифметика дат, разбор и форматирование времени и количества.
#include "DateTime.h"

#include <cwchar>

namespace {
// Алгоритм перевода даты в номер дня (H. Hinnant, days_from_civil).
int daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400;
    const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

std::wstring two(int v) {
    wchar_t b[8];
    swprintf(b, 8, L"%02d", v);
    return b;
}
}  // namespace

int Date::serial() const { return daysFromCivil(year, month, day); }

Date Date::fromSerial(int z) {
    z += 719468;
    const int era = (z >= 0 ? z : z - 146096) / 146097;
    const int doe = z - era * 146097;
    const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int mp = (5 * doy + 2) / 153;
    Date r;
    r.day = doy - (153 * mp + 2) / 5 + 1;
    r.month = mp + (mp < 10 ? 3 : -9);
    r.year = yoe + era * 400 + (r.month <= 2);
    return r;
}

int Date::weekday() const {
    // 01.01.1970 — четверг (индекс 3 при счёте от понедельника).
    int w = (serial() + 3) % 7;
    return w < 0 ? w + 7 : w;
}

std::wstring Date::toString() const { return two(day) + L"." + two(month) + L"." + std::to_wstring(year); }
std::wstring Date::shortString() const { return two(day) + L"." + two(month); }

bool Date::isValid(int y, int m, int d) {
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
    static const int len[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int max = len[m - 1];
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) max = 29;
    return d <= max;
}

bool Date::parse(const std::wstring& s, Date& out) {
    int d = 0, m = 0, y = 0;
    wchar_t tail = 0;
    if (swscanf(s.c_str(), L"%d.%d.%d%lc", &d, &m, &y, &tail) != 3) return false;
    if (!isValid(y, m, d)) return false;
    out.year = y; out.month = m; out.day = d;
    return true;
}

DateTime DateTime::fromStamp(long long stamp) {
    long long days = stamp >= 0 ? stamp / 1440 : -((-stamp + 1439) / 1440);
    DateTime r;
    r.date = Date::fromSerial(static_cast<int>(days));
    r.minutes = static_cast<int>(stamp - days * 1440);
    return r;
}

namespace TimeOfDay {
std::wstring format(int minutes) { return two(minutes / 60) + L":" + two(minutes % 60); }

bool parse(const std::wstring& s, int& minutes) {
    int h = -1, m = -1;
    wchar_t tail = 0;
    if (swscanf(s.c_str(), L"%d:%d%lc", &h, &m, &tail) != 2) return false;
    if (h < 0 || h > 23 || m < 0 || m > 59) return false;
    minutes = h * 60 + m;
    return true;
}
}  // namespace TimeOfDay

namespace Quantity {
int fromText(const std::wstring& raw) {
    std::wstring s;
    for (wchar_t c : raw) if (c != L' ') s += (c == L',') ? L'.' : c;
    if (s == L"½") return 2;
    if (s == L"¼") return 1;
    if (s == L"¾") return 3;
    if (s.empty()) return -1;
    wchar_t* end = nullptr;
    double v = wcstod(s.c_str(), &end);
    if (end == nullptr || *end != 0 || v <= 0 || v > 1000) return -1;
    double q = v * 4.0;
    int iq = static_cast<int>(q + 0.5);
    if (q - iq > 1e-9 || iq - q > 1e-9) return -1;   // только шаг 0,25
    return iq;
}

std::wstring toText(int quarters) {
    int whole = quarters / 4, rest = quarters % 4;
    static const wchar_t* frac[] = {L"", L"¼", L"½", L"¾"};
    if (whole == 0 && rest == 0) return L"0";
    std::wstring r = whole > 0 ? std::to_wstring(whole) : L"";
    return r + frac[rest];
}
}  // namespace Quantity

const wchar_t* weekdayName(int w) {
    static const wchar_t* n[] = {L"понедельник", L"вторник", L"среда", L"четверг",
                                 L"пятница", L"суббота", L"воскресенье"};
    return n[(w % 7 + 7) % 7];
}

const wchar_t* weekdayShort(int w) {
    static const wchar_t* n[] = {L"пн", L"вт", L"ср", L"чт", L"пт", L"сб", L"вс"};
    return n[(w % 7 + 7) % 7];
}
