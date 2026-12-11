// Dialogs.cpp — реализация диалоговых окон PillTrack.
#include "Dialogs.h"
#include "Schedule.h"

#include <commctrl.h>

using Theme::px;

namespace {
enum {
    IDC_OK = 1, IDC_CANCEL = 2,
    IDC_NAME = 100, IDC_FORM, IDC_DOSAGE, IDC_SCHEME, IDC_AMOUNT, IDC_INSTR, IDC_EVERYN, IDC_START,
    IDC_DURATION, IDC_STOCK, IDC_BUYAHEAD, IDC_NOTE, IDC_HINT,
    IDC_DAY = 140, IDC_TIME = 150, IDC_PAUSE_DATE = 170, IDC_PAUSE_OPEN, IDC_LIST = 180, IDC_QTY, IDC_WHEN
};

void fillCombo(HWND c, std::initializer_list<std::wstring> items, int sel) {
    for (const std::wstring& s : items) SendMessageW(c, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.c_str()));
    SendMessageW(c, CB_SETCURSEL, sel, 0);
}

int comboIndex(HWND c) { return static_cast<int>(SendMessageW(c, CB_GETCURSEL, 0, 0)); }

int toInt(const std::wstring& s, int def) {
    if (s.empty()) return def;
    wchar_t* end = nullptr;
    long v = wcstol(s.c_str(), &end, 10);
    return (end && *end == 0) ? static_cast<int>(v) : -100000;
}
}  // namespace

// ---------------------------------------------------------------------------
// CourseDialog

bool CourseDialog::show(HWND owner, bool isNew) {
    return run(owner, isNew ? L"PillTrack — новый курс приёма" : L"PillTrack — изменение курса", 760, 560);
}

void CourseDialog::onCreate() {
    HWND h = hwnd_;
    int x1 = px(20), x2 = px(390), x3 = px(580);
    int y = px(14);
    HWND t = Theme::label(h, c_.id ? L"Изменение курса приёма" : L"Новый курс приёма", x1, y, px(400), px(30));
    SendMessageW(t, WM_SETFONT, reinterpret_cast<WPARAM>(Theme::titleFont()), TRUE);
    y += px(40);

    Theme::label(h, L"Название препарата *", x1, y, px(350), px(22));
    Theme::label(h, L"Форма выпуска", x2, y, px(180), px(22));
    Theme::label(h, L"Дозировка", x3, y, px(160), px(22));
    y += px(22);
    name_ = Theme::edit(h, IDC_NAME, x1, y, px(355), px(28));
    form_ = Theme::combo(h, IDC_FORM, x2, y, px(175), px(200));
    fillCombo(form_, {L"Таблетка", L"Капсула", L"Капли", L"Порошок", L"Другое"}, static_cast<int>(m_.form));
    dosage_ = Theme::edit(h, IDC_DOSAGE, x3, y, px(160), px(28));
    y += px(40);

    Theme::label(h, L"Схема приёма *", x1, y, px(200), px(22));
    Theme::label(h, L"На приём * (шаг ¼)", px(220), y, px(160), px(22));
    Theme::label(h, L"Указание", x2, y, px(180), px(22));
    Theme::label(h, L"Каждые N дней", x3, y, px(160), px(22));
    y += px(22);
    scheme_ = Theme::combo(h, IDC_SCHEME, x1, y, px(185), px(200));
    fillCombo(scheme_, {L"Ежедневно", L"По дням недели", L"Каждые N дней", L"По необходимости"},
              static_cast<int>(c_.scheme));
    amount_ = Theme::edit(h, IDC_AMOUNT, px(220), y, px(155), px(28));
    instruction_ = Theme::combo(h, IDC_INSTR, x2, y, px(175), px(200));
    fillCombo(instruction_, {L"До еды", L"После еды", L"Во время еды", L"Независимо от еды", L"Вечером"},
              static_cast<int>(c_.instruction));
    everyN_ = Theme::edit(h, IDC_EVERYN, x3, y, px(160), px(28), ES_NUMBER);
    y += px(40);

    Theme::label(h, L"Дни недели", x1, y + px(4), px(100), px(22));
    for (int i = 0; i < 7; ++i)
        days_[i] = Theme::check(h, weekdayShort(i), IDC_DAY + i, px(120) + i * px(62), y + px(2), px(58), px(24));
    y += px(36);

    Theme::label(h, L"Время приёма * (ЧЧ:ММ, от 1 до 6 значений)", x1, y, px(500), px(22));
    y += px(22);
    for (int i = 0; i < 6; ++i)
        times_[i] = Theme::edit(h, IDC_TIME + i, x1 + i * px(120), y, px(105), px(28));
    y += px(40);

    Theme::label(h, L"Дата начала *", x1, y, px(170), px(22));
    Theme::label(h, L"Длительность, дн. (0 — бессрочно)", px(200), y, px(260), px(22));
    Theme::label(h, L"В наличии, шт.", px(470), y, px(130), px(22));
    Theme::label(h, L"Напомнить о покупке за, дн.", px(610), y - px(0), px(140), px(22));
    y += px(22);
    start_ = Theme::edit(h, IDC_START, x1, y, px(165), px(28));
    duration_ = Theme::edit(h, IDC_DURATION, px(200), y, px(250), px(28), ES_NUMBER);
    stock_ = Theme::edit(h, IDC_STOCK, px(470), y, px(125), px(28));
    buyAhead_ = Theme::edit(h, IDC_BUYAHEAD, px(610), y, px(130), px(28), ES_NUMBER);
    y += px(40);

    Theme::label(h, L"Примечание", x1, y, px(200), px(22));
    y += px(22);
    note_ = Theme::edit(h, IDC_NOTE, x1, y, px(720), px(28));
    y += px(40);
    hint_ = Theme::label(h, L"", x1, y, px(720), px(24), IDC_HINT);
    y += px(36);
    Theme::button(h, L"Отмена", IDC_CANCEL, px(440), y, px(140), px(36));
    Theme::button(h, L"Сохранить", IDC_OK, px(600), y, px(140), px(36), Theme::ButtonKind::Primary);

    // Заполнение полей значениями курса.
    Theme::setText(name_, m_.name);
    Theme::setText(dosage_, m_.dosage);
    Theme::setText(amount_, Quantity::toText(c_.amount));
    Theme::setText(everyN_, std::to_wstring(c_.everyN));
    for (int i = 0; i < 7; ++i)
        SendMessageW(days_[i], BM_SETCHECK, (c_.weekdayMask >> i) & 1 ? BST_CHECKED : BST_UNCHECKED, 0);
    for (size_t i = 0; i < c_.times.size() && i < 6; ++i) Theme::setText(times_[i], TimeOfDay::format(c_.times[i]));
    Theme::setText(start_, c_.start.toString());
    Theme::setText(duration_, std::to_wstring(c_.durationDays));
    Theme::setText(stock_, Quantity::toText(m_.stock));
    Theme::setText(buyAhead_, std::to_wstring(m_.buyAheadDays));
    Theme::setText(note_, c_.note);
    SendMessageW(start_, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"ДД.ММ.ГГГГ"));
    updateSchemeFields();
    updateHint();
    SetFocus(name_);
}

void CourseDialog::updateSchemeFields() {
    int s = comboIndex(scheme_);
    for (HWND d : days_) EnableWindow(d, s == 1);
    EnableWindow(everyN_, s == 2);
    for (HWND t : times_) EnableWindow(t, s != 3);
    EnableWindow(duration_, s != 3);
}

// Подсказка о запасе: хватит ли его до конца курса (рисунок 5 SRS).
void CourseDialog::updateHint() {
    int perDose = Quantity::fromText(Theme::getText(amount_));
    int stock = Quantity::fromText(Theme::getText(stock_));
    if (Theme::getText(stock_) == L"0") stock = 0;
    int duration = toInt(Theme::getText(duration_), 0);
    int count = 0;
    for (HWND t : times_) {
        int m;
        if (TimeOfDay::parse(Theme::getText(t), m)) ++count;
    }
    std::wstring text;
    if (comboIndex(scheme_) == 0 && perDose > 0 && stock >= 0 && duration > 0 && count > 0) {
        int need = perDose * count * duration;
        if (need > stock) {
            int days = stock / (perDose * count);
            text = L"⚠ На курс нужно " + Quantity::toText(need) + L", в наличии " + Quantity::toText(stock) +
                   L" — запас закончится раньше курса (хватит на " + std::to_wstring(days) + L" дн.)";
        } else {
            text = L"Запаса хватит на весь курс: нужно " + Quantity::toText(need) + L", в наличии " +
                   Quantity::toText(stock);
        }
    }
    Theme::setText(hint_, text);
}

void CourseDialog::onCommand(int id, int code) {
    if (id == IDC_OK || id == IDOK) {
        if (validateAndSave()) close(true);
    } else if (id == IDC_CANCEL || id == IDCANCEL) {
        close(false);
    } else if (id == IDC_SCHEME && code == CBN_SELCHANGE) {
        updateSchemeFields();
        updateHint();
    } else if (code == EN_CHANGE) {
        updateHint();
    }
}

bool CourseDialog::validateAndSave() {
    std::wstring name = Validator::trim(Theme::getText(name_));
    std::wstring dosage = Validator::trim(Theme::getText(dosage_));
    if (!Validator::isValidName(name)) { warn(L"Укажите название препарата (от 1 до 100 символов)."); SetFocus(name_); return false; }
    if (!Validator::isValidDosage(dosage)) { warn(L"Дозировка — не более 30 символов."); SetFocus(dosage_); return false; }
    int amount = Quantity::fromText(Theme::getText(amount_));
    if (amount <= 0) { warn(L"Количество на приём — число с шагом 0,25, например 1 или 0,5."); SetFocus(amount_); return false; }
    Scheme scheme = static_cast<Scheme>(comboIndex(scheme_));
    int mask = 0;
    for (int i = 0; i < 7; ++i)
        if (SendMessageW(days_[i], BM_GETCHECK, 0, 0) == BST_CHECKED) mask |= 1 << i;
    if (scheme == Scheme::Weekdays && mask == 0) { warn(L"Отметьте хотя бы один день недели."); return false; }
    int everyN = toInt(Theme::getText(everyN_), 2);
    if (scheme == Scheme::EveryNDays && (everyN < 2 || everyN > 30)) { warn(L"N — от 2 до 30 дней."); SetFocus(everyN_); return false; }
    std::vector<int> times;
    for (HWND t : times_) {
        std::wstring s = Validator::trim(Theme::getText(t));
        if (s.empty()) continue;
        int m = 0;
        if (!TimeOfDay::parse(s, m)) { warn(L"Время приёма указывается в формате ЧЧ:ММ, например 08:00."); SetFocus(t); return false; }
        for (int x : times) if (x == m) { warn(L"Время приёма не должно повторяться."); SetFocus(t); return false; }
        times.push_back(m);
    }
    if (scheme != Scheme::AsNeeded && times.empty()) { warn(L"Укажите хотя бы одно время приёма."); SetFocus(times_[0]); return false; }
    Date start;
    if (!Date::parse(Theme::getText(start_), start)) { warn(L"Дата начала — в формате ДД.ММ.ГГГГ."); SetFocus(start_); return false; }
    int duration = toInt(Theme::getText(duration_), 0);
    if (duration < 0 || duration > 365) { warn(L"Длительность — от 0 (бессрочно) до 365 дней."); SetFocus(duration_); return false; }
    std::wstring stockText = Validator::trim(Theme::getText(stock_));
    int stock = stockText.empty() || stockText == L"0" ? 0 : Quantity::fromText(stockText);
    if (stock < 0) { warn(L"Запас — число с шагом 0,25."); SetFocus(stock_); return false; }
    int buyAhead = toInt(Theme::getText(buyAhead_), 5);
    if (buyAhead < 1 || buyAhead > 14) { warn(L"Напоминание о покупке — за 1–14 дней."); SetFocus(buyAhead_); return false; }

    m_.name = name;
    m_.dosage = dosage;
    m_.form = static_cast<MedForm>(comboIndex(form_));
    m_.stock = stock;
    m_.buyAheadDays = buyAhead;
    c_.scheme = scheme;
    c_.weekdayMask = mask;
    c_.everyN = everyN;
    c_.times = scheme == Scheme::AsNeeded ? std::vector<int>() : times;
    c_.amount = amount;
    c_.instruction = static_cast<Instruction>(comboIndex(instruction_));
    c_.start = start;
    c_.durationDays = scheme == Scheme::AsNeeded ? 0 : duration;
    c_.note = Validator::trim(Theme::getText(note_));
    return true;
}

// ---------------------------------------------------------------------------
// PauseDialog

bool PauseDialog::show(HWND owner, const std::wstring& medicineTitle) {
    title_ = medicineTitle;
    return run(owner, L"PillTrack — пауза курса", 440, 220);
}

void PauseDialog::onCreate() {
    Theme::label(hwnd_, (L"Приостановить курс: " + title_).c_str(), px(20), px(16), px(400), px(24));
    Theme::label(hwnd_, L"Последний день паузы:", px(20), px(56), px(190), px(24));
    date_ = Theme::edit(hwnd_, IDC_PAUSE_DATE, px(215), px(52), px(150), px(28));
    Theme::setText(date_, until_.toString());
    open_ = Theme::check(hwnd_, L"До ручного возобновления", IDC_PAUSE_OPEN, px(20), px(96), px(300), px(26));
    Theme::button(hwnd_, L"Отмена", IDC_CANCEL, px(140), px(160), px(130), px(36));
    Theme::button(hwnd_, L"Приостановить", IDC_OK, px(285), px(160), px(140), px(36), Theme::ButtonKind::Primary);
}

void PauseDialog::onCommand(int id, int) {
    if (id == IDC_PAUSE_OPEN) {
        EnableWindow(date_, SendMessageW(open_, BM_GETCHECK, 0, 0) != BST_CHECKED);
    } else if (id == IDC_OK || id == IDOK) {
        openEnded_ = SendMessageW(open_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (!openEnded_) {
            Date d;
            if (!Date::parse(Theme::getText(date_), d) || d < today_) {
                warn(L"Укажите дату не раньше сегодняшней в формате ДД.ММ.ГГГГ.");
                return;
            }
            until_ = d;
        }
        close(true);
    } else if (id == IDC_CANCEL || id == IDCANCEL) {
        close(false);
    }
}

// ---------------------------------------------------------------------------
// IntakeDialog

bool IntakeDialog::show(HWND owner) { return run(owner, L"PillTrack — разовый приём", 440, 250); }

void IntakeDialog::onCreate() {
    Theme::label(hwnd_, L"Препарат «по необходимости»", px(20), px(16), px(400), px(22));
    list_ = Theme::combo(hwnd_, IDC_LIST, px(20), px(40), px(400), px(200));
    for (const auto& c : courses_)
        SendMessageW(list_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(c.second.c_str()));
    SendMessageW(list_, CB_SETCURSEL, 0, 0);
    Theme::label(hwnd_, L"Количество", px(20), px(84), px(190), px(22));
    Theme::label(hwnd_, L"Время приёма", px(230), px(84), px(190), px(22));
    qty_ = Theme::edit(hwnd_, IDC_QTY, px(20), px(108), px(190), px(28));
    time_ = Theme::edit(hwnd_, IDC_WHEN, px(230), px(108), px(190), px(28));
    Theme::setText(qty_, L"1");
    Theme::setText(time_, TimeOfDay::format(when_.minutes));
    Theme::button(hwnd_, L"Отмена", IDC_CANCEL, px(140), px(190), px(130), px(36));
    Theme::button(hwnd_, L"Отметить", IDC_OK, px(285), px(190), px(135), px(36), Theme::ButtonKind::Primary);
}

void IntakeDialog::onCommand(int id, int) {
    if (id == IDC_OK || id == IDOK) {
        int sel = comboIndex(list_);
        int q = Quantity::fromText(Theme::getText(qty_));
        int m = 0;
        if (sel < 0) { warn(L"Выберите препарат."); return; }
        if (q <= 0) { warn(L"Количество — число с шагом 0,25."); return; }
        if (!TimeOfDay::parse(Theme::getText(time_), m) || m > when_.minutes) {
            warn(L"Время приёма — в формате ЧЧ:ММ и не позже текущего.");
            return;
        }
        courseId_ = courses_[sel].first;
        amount_ = q;
        when_.minutes = m;
        close(true);
    } else if (id == IDC_CANCEL || id == IDCANCEL) {
        close(false);
    }
}
