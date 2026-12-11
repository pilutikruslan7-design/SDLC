// FileStorage.cpp — чтение и запись файлов profiles.csv, medicines.csv, courses.csv,
// marks.csv и settings.csv. Модуль хранения — единственное место, знающее формат файлов.
#include "FileStorage.h"
#include "Schedule.h"

#include <windows.h>
#include <shlobj.h>

#include <cstdio>

namespace {
std::string toUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

std::wstring fromUtf8(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

int toInt(const std::wstring& s, int def = 0) {
    if (s.empty()) return def;
    wchar_t* end = nullptr;
    long v = wcstol(s.c_str(), &end, 10);
    return (end && *end == 0) ? static_cast<int>(v) : def;
}

std::wstring dateText(const Date& d) { return d.toString(); }
Date dateOf(const std::wstring& s) {
    Date d;
    Date::parse(s, d);
    return d;
}

std::wstring join(const std::vector<std::wstring>& v) {
    std::wstring r;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) r += L';';
        r += v[i];
    }
    return r + L"\r\n";
}

std::wstring timesText(const std::vector<int>& t) {
    std::wstring r;
    for (size_t i = 0; i < t.size(); ++i) {
        if (i) r += L' ';
        r += TimeOfDay::format(t[i]);
    }
    return r;
}

std::vector<int> timesOf(const std::wstring& s) {
    std::vector<int> r;
    size_t pos = 0;
    while (pos < s.size()) {
        size_t sp = s.find(L' ', pos);
        std::wstring part = s.substr(pos, sp == std::wstring::npos ? std::wstring::npos : sp - pos);
        int m = 0;
        if (TimeOfDay::parse(part, m)) r.push_back(m);
        if (sp == std::wstring::npos) break;
        pos = sp + 1;
    }
    return r;
}
}  // namespace

std::wstring FileStorage::defaultDir() {
    wchar_t* base = nullptr;
    std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &base))) {
        dir = std::wstring(base) + L"\\PillTrack";
        CoTaskMemFree(base);
    } else {
        dir = L".\\PillTrack";
    }
    return dir;
}

std::vector<std::wstring> FileStorage::split(const std::wstring& line) {
    std::vector<std::wstring> r;
    std::wstring cur;
    for (wchar_t c : line) {
        if (c == L';') { r.push_back(cur); cur.clear(); }
        else if (c != L'\r' && c != L'\n') cur += c;
    }
    r.push_back(cur);
    return r;
}

bool FileStorage::exists() const {
    return GetFileAttributesW((dir_ + L"\\courses.csv").c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool FileStorage::writeFile(const std::wstring& name, const std::wstring& text) const {
    CreateDirectoryW(dir_.c_str(), nullptr);
    std::wstring path = dir_ + L"\\" + name, tmp = path + L".tmp";
    FILE* f = _wfopen(tmp.c_str(), L"wb");
    if (!f) return false;
    static const unsigned char bom[] = {0xEF, 0xBB, 0xBF};
    std::string data = toUtf8(text);
    bool ok = fwrite(bom, 1, 3, f) == 3 && fwrite(data.data(), 1, data.size(), f) == data.size();
    ok = (fflush(f) == 0) && ok;
    fclose(f);
    if (!ok) { DeleteFileW(tmp.c_str()); return false; }
    // Атомарная замена: при сбое остаётся прежний файл целиком (REQ-REL-001).
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

bool FileStorage::readFile(const std::wstring& name, std::vector<std::wstring>& lines) const {
    lines.clear();
    FILE* f = _wfopen((dir_ + L"\\" + name).c_str(), L"rb");
    if (!f) return false;
    std::string data;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) data.append(buf, n);
    fclose(f);
    if (data.size() >= 3 && static_cast<unsigned char>(data[0]) == 0xEF) data.erase(0, 3);
    std::wstring text = fromUtf8(data);
    size_t pos = 0;
    while (pos < text.size()) {
        size_t e = text.find(L'\n', pos);
        std::wstring line = text.substr(pos, e == std::wstring::npos ? std::wstring::npos : e - pos);
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
        if (e == std::wstring::npos) break;
        pos = e + 1;
    }
    return true;
}

bool FileStorage::save(const PillRepository& repo) const {
    std::wstring p = L"id;name\r\n";
    for (const Profile& x : repo.profiles()) p += join({std::to_wstring(x.id), x.name});

    std::wstring m = L"id;profile;name;form;dosage;stock;buyAhead\r\n";
    for (const Medicine& x : repo.medicines())
        m += join({std::to_wstring(x.id), std::to_wstring(x.profileId), x.name,
                   std::to_wstring(static_cast<int>(x.form)), x.dosage, std::to_wstring(x.stock),
                   std::to_wstring(x.buyAheadDays)});

    std::wstring c = L"id;medicine;scheme;weekdays;everyN;times;amount;instruction;start;duration;"
                     L"state;pausedUntil;openEnded;finishedOn;note\r\n";
    for (const Course& x : repo.courses())
        c += join({std::to_wstring(x.id), std::to_wstring(x.medicineId),
                   std::to_wstring(static_cast<int>(x.scheme)), std::to_wstring(x.weekdayMask),
                   std::to_wstring(x.everyN), timesText(x.times), std::to_wstring(x.amount),
                   std::to_wstring(static_cast<int>(x.instruction)), dateText(x.start),
                   std::to_wstring(x.durationDays), std::to_wstring(static_cast<int>(x.state)),
                   dateText(x.pausedUntil), x.pauseOpenEnded ? L"1" : L"0", dateText(x.finishedOn), x.note});

    std::wstring k = L"course;date;planned;status;actualDate;actualTime;snoozeDate;snoozeTime;amount;auto\r\n";
    for (const Mark& x : repo.marks())
        k += join({std::to_wstring(x.courseId), dateText(x.date), std::to_wstring(x.plannedMinutes),
                   std::to_wstring(static_cast<int>(x.status)), dateText(x.actual.date),
                   std::to_wstring(x.actual.minutes), dateText(x.snoozeUntil.date),
                   std::to_wstring(x.snoozeUntil.minutes), std::to_wstring(x.amount),
                   x.automatic ? L"1" : L"0"});

    const Settings& s = repo.settings();
    std::wstring st = L"key;value\r\n";
    st += join({L"autoSkipMinutes", std::to_wstring(s.autoSkipMinutes)});
    st += join({L"autostart", s.autostart ? L"1" : L"0"});
    st += join({L"largeFont", s.largeFont ? L"1" : L"0"});
    st += join({L"currentProfile", std::to_wstring(s.currentProfile)});
    st += join({L"lastSeen", std::to_wstring(s.lastSeen)});

    return writeFile(L"profiles.csv", p) && writeFile(L"medicines.csv", m) &&
           writeFile(L"courses.csv", c) && writeFile(L"marks.csv", k) && writeFile(L"settings.csv", st);
}

bool FileStorage::load(PillRepository& repo) const {
    std::vector<std::wstring> lines;
    std::vector<Profile> profiles;
    std::vector<Medicine> meds;
    std::vector<Course> courses;
    std::vector<Mark> marks;
    Settings settings;

    if (!readFile(L"profiles.csv", lines)) return false;
    for (size_t i = 1; i < lines.size(); ++i) {
        auto f = split(lines[i]);
        if (f.size() != 2) return false;
        profiles.push_back({toInt(f[0]), f[1]});
    }
    if (!readFile(L"medicines.csv", lines)) return false;
    for (size_t i = 1; i < lines.size(); ++i) {
        auto f = split(lines[i]);
        if (f.size() != 7) return false;
        Medicine m;
        m.id = toInt(f[0]); m.profileId = toInt(f[1]); m.name = f[2];
        m.form = static_cast<MedForm>(toInt(f[3]) % 5); m.dosage = f[4];
        m.stock = toInt(f[5]); m.buyAheadDays = toInt(f[6], 5);
        meds.push_back(m);
    }
    if (!readFile(L"courses.csv", lines)) return false;
    for (size_t i = 1; i < lines.size(); ++i) {
        auto f = split(lines[i]);
        if (f.size() != 15) return false;
        Course c;
        c.id = toInt(f[0]); c.medicineId = toInt(f[1]);
        c.scheme = static_cast<Scheme>(toInt(f[2]) % 4); c.weekdayMask = toInt(f[3]);
        c.everyN = toInt(f[4], 2); c.times = timesOf(f[5]); c.amount = toInt(f[6], 4);
        c.instruction = static_cast<Instruction>(toInt(f[7]) % 5); c.start = dateOf(f[8]);
        c.durationDays = toInt(f[9]); c.state = static_cast<CourseState>(toInt(f[10]) % 3);
        c.pausedUntil = dateOf(f[11]); c.pauseOpenEnded = f[12] == L"1";
        c.finishedOn = dateOf(f[13]); c.note = f[14];
        courses.push_back(c);
    }
    if (!readFile(L"marks.csv", lines)) return false;
    for (size_t i = 1; i < lines.size(); ++i) {
        auto f = split(lines[i]);
        if (f.size() != 10) return false;
        Mark k;
        k.courseId = toInt(f[0]); k.date = dateOf(f[1]); k.plannedMinutes = toInt(f[2]);
        k.status = static_cast<DoseStatus>(toInt(f[3]) % 4);
        k.actual = DateTime{dateOf(f[4]), toInt(f[5])};
        k.snoozeUntil = DateTime{dateOf(f[6]), toInt(f[7])};
        k.amount = toInt(f[8]); k.automatic = f[9] == L"1";
        marks.push_back(k);
    }
    if (readFile(L"settings.csv", lines)) {
        for (size_t i = 1; i < lines.size(); ++i) {
            auto f = split(lines[i]);
            if (f.size() != 2) continue;
            if (f[0] == L"autoSkipMinutes") settings.autoSkipMinutes = toInt(f[1], 120);
            else if (f[0] == L"autostart") settings.autostart = f[1] == L"1";
            else if (f[0] == L"largeFont") settings.largeFont = f[1] == L"1";
            else if (f[0] == L"currentProfile") settings.currentProfile = toInt(f[1], 1);
            else if (f[0] == L"lastSeen") settings.lastSeen = _wtoi64(f[1].c_str());
        }
    }
    repo.replaceAll(profiles, meds, courses, marks, settings);
    return true;
}

void FileStorage::fillDemo(PillRepository& repo, const Date& today) {
    std::vector<Profile> profiles = {{1, L"Я"}, {2, L"Мама"}};
    std::vector<Medicine> meds;
    std::vector<Course> courses;
    auto add = [&](int profile, const wchar_t* name, MedForm form, const wchar_t* dosage, int stockUnits,
                   Scheme scheme, std::vector<int> times, int amount, Instruction ins, int startOffset,
                   int duration, int mask = 0) {
        Medicine m;
        m.id = static_cast<int>(meds.size()) + 1;
        m.profileId = profile; m.name = name; m.form = form; m.dosage = dosage;
        m.stock = stockUnits * 4;
        meds.push_back(m);
        Course c;
        c.id = m.id; c.medicineId = m.id; c.scheme = scheme; c.times = times; c.amount = amount;
        c.instruction = ins; c.start = today.addDays(startOffset); c.durationDays = duration;
        c.weekdayMask = mask;
        courses.push_back(c);
    };
    add(1, L"Метформин", MedForm::Tablet, L"500 мг", 23, Scheme::Daily, {8 * 60, 20 * 60}, 2,
        Instruction::AfterMeal, -40, 0);
    add(1, L"Амоксициллин", MedForm::Capsule, L"500 мг", 9, Scheme::Daily, {8 * 60, 14 * 60, 20 * 60}, 4,
        Instruction::AfterMeal, -2, 7);
    add(1, L"Аторвастатин", MedForm::Tablet, L"20 мг", 4, Scheme::Daily, {21 * 60}, 4,
        Instruction::Evening, -60, 0);
    add(1, L"Витамин D3", MedForm::Capsule, L"2000 МЕ", 18, Scheme::Weekdays, {9 * 60}, 4,
        Instruction::WithMeal, -20, 0, 0x15);
    add(1, L"Ибупрофен", MedForm::Tablet, L"200 мг", 9, Scheme::AsNeeded, {}, 4, Instruction::AfterMeal, -30, 0);
    add(1, L"Метамфетамин", MedForm::Tablet, L"500 г", 30, Scheme::Daily, {8 * 60, 14 * 60, 20 * 60}, 4,
        Instruction::Any, -3, 0);
    add(1, L"Морфий", MedForm::Tablet, L"500 г", 30, Scheme::Daily, {8 * 60, 14 * 60, 20 * 60}, 4,
        Instruction::Any, -3, 0);
    add(1, L"Гашиш", MedForm::Other, L"1 г", 20, Scheme::Daily, {21 * 60}, 4, Instruction::Evening, -3, 0);
    add(1, L"Трава", MedForm::Other, L"1 г", 20, Scheme::Daily, {21 * 60}, 4, Instruction::Evening, -3, 0);
    add(1, L"Сахар", MedForm::Powder, L"5 г", 50, Scheme::Daily, {8 * 60, 14 * 60, 20 * 60}, 8,
        Instruction::WithMeal, -3, 0);
    add(1, L"Насвай", MedForm::Other, L"1 г", 10, Scheme::Weekdays, {12 * 60}, 4, Instruction::Any, -3, 0,
        1 << 3);
    add(1, L"Героин", MedForm::Powder, L"1 г", 20, Scheme::Daily, {22 * 60}, 4, Instruction::Evening, -3, 0);
    add(1, L"ЛСД", MedForm::Other, L"100 мкг", 5, Scheme::Weekdays, {22 * 60}, 4, Instruction::Any, -3, 0,
        1 << 5);
    add(1, L"Пудра", MedForm::Powder, L"1 г", 10, Scheme::Weekdays, {23 * 60}, 4, Instruction::Any, -3, 0,
        1 << 4);
    add(2, L"Лозартан", MedForm::Tablet, L"50 мг", 26, Scheme::Daily, {9 * 60}, 4, Instruction::Any, -90, 0);
    add(2, L"Омепразол", MedForm::Capsule, L"20 мг", 12, Scheme::Daily, {7 * 60 + 30}, 4,
        Instruction::BeforeMeal, -5, 14);

    std::vector<Mark> marks;
    // Утренние дозы сегодня отмечены как принятые — для наглядности демонстрации.
    for (int courseId : {1, 2}) {
        Mark k;
        k.courseId = courseId;
        k.date = today;
        k.plannedMinutes = 8 * 60;
        k.status = DoseStatus::Taken;
        k.actual = DateTime{today, 8 * 60 + 4};
        marks.push_back(k);
    }
    // История за прошедшую неделю: большинство доз принято, часть пропущена.
    for (int back = 6; back >= 1; --back) {
        Date day = today.addDays(-back);
        for (const Course& c : courses) {
            for (int t : Scheduler::timesOn(c, day)) {
                Mark k;
                k.courseId = c.id;
                k.date = day;
                k.plannedMinutes = t;
                bool skip = (c.id * 7 + back * 3 + t / 60) % 9 == 0;
                k.status = skip ? DoseStatus::Skipped : DoseStatus::Taken;
                k.actual = DateTime{day, t}.addMinutes(skip ? 120 : (c.id + back) % 15);
                k.automatic = skip;
                marks.push_back(k);
            }
        }
    }
    Settings s;
    repo.replaceAll(profiles, meds, courses, marks, s);
}
