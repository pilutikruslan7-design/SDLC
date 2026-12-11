// MainWindow.cpp — главное окно: шапка с вкладками и профилем, расписание на день, препараты,
// настройки, значок в трее и напоминания о приёме.
#include "MainWindow.h"
#include "Dialogs.h"
#include "Schedule.h"
#include "Theme.h"

#include <commctrl.h>

using Theme::px;

namespace {
enum {
    IDC_TAB = 10, IDC_PROFILE = 20,
    IDC_TODAY_LIST = 100, IDC_TAKE, IDC_SKIP, IDC_INTAKE, IDC_BANNER_CLOSE,
    IDC_SEARCH = 200, IDC_FILTER, IDC_ADD, IDC_MED_LIST, IDC_EDIT, IDC_PAUSE, IDC_FINISH, IDC_REFILL,
    IDC_AUTOSTART = 300, IDC_LARGE_FONT, IDC_AUTOSKIP, IDC_PROFILES,
    IDT_CLOCK = 1
};
const int kHeader = 64;
const int kAutoSkipValues[] = {30, 60, 120, 180, 240};

void setItem(HWND list, int row, int col, const std::wstring& text, LPARAM param = 0) {
    if (col == 0) {
        LVITEMW it = {};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = row;
        it.pszText = const_cast<wchar_t*>(text.c_str());
        it.lParam = param;
        ListView_InsertItem(list, &it);
    } else {
        ListView_SetItemText(list, row, col, const_cast<wchar_t*>(text.c_str()));
    }
}

int selectedRow(HWND list) { return ListView_GetNextItem(list, -1, LVNI_SELECTED); }

std::wstring statusText(const Dose& d) {
    switch (d.status) {
        case DoseStatus::Taken:
            return (d.asNeeded ? L"разовый приём " : L"✓ принято ") + TimeOfDay::format(d.actual.minutes);
        case DoseStatus::Snoozed: return L"отложено до " + TimeOfDay::format(d.snoozeUntil.minutes);
        case DoseStatus::Skipped: return L"✗ пропущено";
        default: return L"ожидает";
    }
}

std::wstring schemeText(const Course& c) {
    switch (c.scheme) {
        case Scheme::Daily: return L"ежедневно";
        case Scheme::Weekdays: {
            std::wstring r;
            for (int i = 0; i < 7; ++i)
                if ((c.weekdayMask >> i) & 1) r += (r.empty() ? L"" : L", ") + std::wstring(weekdayShort(i));
            return r;
        }
        case Scheme::EveryNDays: return L"каждые " + std::to_wstring(c.everyN) + L" дн.";
        default: return L"по необх.";
    }
}

std::wstring doseKey(const Dose& d) {
    return std::to_wstring(d.course->id) + L"|" + d.date.toString() + L"|" + std::to_wstring(d.plannedMinutes) +
           L"|" + std::to_wstring(d.status == DoseStatus::Snoozed ? d.snoozeUntil.stamp() : 0);
}
}  // namespace

DateTime MainWindow::now() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    DateTime t;
    t.date.year = st.wYear;
    t.date.month = st.wMonth;
    t.date.day = st.wDay;
    t.minutes = st.wHour * 60 + st.wMinute;
    return t;
}

bool MainWindow::create(HINSTANCE inst, int show, bool startInTray) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hbrBackground = Theme::pageBrush();
    wc.lpszClassName = L"PillTrackMain";
    RegisterClassW(&wc);

    RECT r = {0, 0, px(1220), px(720)};
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    AdjustWindowRect(&r, style, FALSE);
    hwnd_ = CreateWindowExW(0, L"PillTrackMain", L"PillTrack — сегодня", style, CW_USEDEFAULT, CW_USEDEFAULT,
                            r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, this);
    if (!hwnd_) return false;
    repo_.addListener(this);
    HICON small = static_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
    tray_.add(hwnd_, small, L"PillTrack — напоминания о приёме");
    if (!startInTray) {
        ShowWindow(hwnd_, show);
        UpdateWindow(hwnd_);
    } else {
        trayHintShown_ = true;
    }
    SetTimer(hwnd_, IDT_CLOCK, 20 * 1000, nullptr);
    return true;
}

LRESULT CALLBACK MainWindow::proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    MainWindow* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        self = static_cast<MainWindow*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        self->hwnd_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    return self ? self->handle(msg, wp, lp) : DefWindowProcW(h, msg, wp, lp);
}

LRESULT MainWindow::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            createControls();
            return 0;
        case WM_SIZE:
            layout();
            return 0;
        case WM_GETMINMAXINFO: {
            auto* mm = reinterpret_cast<MINMAXINFO*>(lp);
            mm->ptMinTrackSize.x = px(1000);
            mm->ptMinTrackSize.y = px(600);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd_, &ps);
            paint(dc);
            EndPaint(hwnd_, &ps);
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_COMMAND:
            onCommand(LOWORD(wp), HIWORD(wp));
            return 0;
        case WM_NOTIFY:
            return onNotify(reinterpret_cast<NMHDR*>(lp));
        case WM_DRAWITEM:
            Theme::drawButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp));
            return TRUE;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
            if (reinterpret_cast<HWND>(lp) == profileLabel_) {
                HDC dc = reinterpret_cast<HDC>(wp);
                SetTextColor(dc, RGB(255, 255, 255));
                SetBkColor(dc, Theme::kNavy);
                return reinterpret_cast<LRESULT>(Theme::navyBrush());
            }
            return Theme::handleCtlColor(msg, wp, lp);
        case WM_TIMER:
            onTimer();
            return 0;
        case TrayIcon::kMessage:
            // Значок в трее: двойной щелчок — открыть окно, правая кнопка — меню (REQ-FUNC-017).
            if (lp == WM_LBUTTONDBLCLK || lp == NIN_BALLOONUSERCLICK) restoreFromTray();
            else if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) tray_.showMenu();
            return 0;
        case WM_CLOSE:
            // Закрытие окна сворачивает приложение в трей, чтобы напоминания продолжали работать.
            hideToTray();
            return 0;
        case WM_QUERYENDSESSION:
            return TRUE;
        case WM_DESTROY:
            KillTimer(hwnd_, IDT_CLOCK);
            repo_.setLastSeen(now().stamp());
            storage_.save(repo_);
            tray_.remove();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

void MainWindow::createControls() {
    const wchar_t* tabNames[] = {L"Сегодня", L"Препараты", L"Статистика", L"Настройки"};
    for (int i = 0; i < 4; ++i)
        tabs_[i] = Theme::button(hwnd_, tabNames[i], IDC_TAB + i, 0, 0, 10, 10, Theme::ButtonKind::Tab);
    profileLabel_ = Theme::label(hwnd_, L"Профиль:", 0, 0, 10, 10);
    profile_ = Theme::combo(hwnd_, IDC_PROFILE, 0, 0, 10, px(200));

    bannerClose_ = Theme::button(hwnd_, L"Скрыть", IDC_BANNER_CLOSE, 0, 0, 10, 10);
    todayTitle_ = Theme::label(hwnd_, L"", 0, 0, 10, 10);
    SendMessageW(todayTitle_, WM_SETFONT, reinterpret_cast<WPARAM>(Theme::boldFont()), TRUE);
    todayList_ = Theme::listView(hwnd_, IDC_TODAY_LIST, 0, 0, 10, 10);
    Theme::addColumn(todayList_, 0, L"Время", 80);
    Theme::addColumn(todayList_, 1, L"Препарат", 260);
    Theme::addColumn(todayList_, 2, L"Доза", 90);
    Theme::addColumn(todayList_, 3, L"Указание", 160);
    Theme::addColumn(todayList_, 4, L"Статус", 200);
    takeBtn_ = Theme::button(hwnd_, L"✓ Принято", IDC_TAKE, 0, 0, 10, 10, Theme::ButtonKind::Primary);
    skipBtn_ = Theme::button(hwnd_, L"Пропустить", IDC_SKIP, 0, 0, 10, 10);
    intakeBtn_ = Theme::button(hwnd_, L"+ Разовый приём", IDC_INTAKE, 0, 0, 10, 10);
    todayHint_ = Theme::label(hwnd_, L"Выберите дозу в расписании. Отметку можно исправить в течение 24 часов.",
                              0, 0, 10, 10);

    search_ = Theme::edit(hwnd_, IDC_SEARCH, 0, 0, 10, 10);
    SendMessageW(search_, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Поиск по названию"));
    filter_ = Theme::combo(hwnd_, IDC_FILTER, 0, 0, 10, px(200));
    for (const wchar_t* s : {L"Активные курсы", L"Завершённые курсы", L"Все курсы"})
        SendMessageW(filter_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s));
    SendMessageW(filter_, CB_SETCURSEL, 0, 0);
    addBtn_ = Theme::button(hwnd_, L"+ Добавить", IDC_ADD, 0, 0, 10, 10, Theme::ButtonKind::Primary);
    medList_ = Theme::listView(hwnd_, IDC_MED_LIST, 0, 0, 10, 10);
    Theme::addColumn(medList_, 0, L"Препарат", 230);
    Theme::addColumn(medList_, 1, L"Доза", 75);
    Theme::addColumn(medList_, 2, L"Схема", 120);
    Theme::addColumn(medList_, 3, L"Время", 160);
    Theme::addColumn(medList_, 4, L"Курс", 130);
    Theme::addColumn(medList_, 5, L"Остаток", 90);
    Theme::addColumn(medList_, 6, L"Хватит до", 110);
    Theme::addColumn(medList_, 7, L"Указание", 150);
    editBtn_ = Theme::button(hwnd_, L"Изменить", IDC_EDIT, 0, 0, 10, 10);
    pauseBtn_ = Theme::button(hwnd_, L"Пауза", IDC_PAUSE, 0, 0, 10, 10);
    finishBtn_ = Theme::button(hwnd_, L"Завершить", IDC_FINISH, 0, 0, 10, 10);
    refillBtn_ = Theme::button(hwnd_, L"Пополнить запас", IDC_REFILL, 0, 0, 10, 10);
    medFooter_ = Theme::label(hwnd_, L"", 0, 0, 10, 10);

    setTitle_ = Theme::label(hwnd_, L"Настройки приложения", 0, 0, 10, 10);
    SendMessageW(setTitle_, WM_SETFONT, reinterpret_cast<WPARAM>(Theme::boldFont()), TRUE);
    autostart_ = Theme::check(hwnd_, L"Запускать PillTrack вместе с Windows (в области уведомлений)", IDC_AUTOSTART,
                              0, 0, 10, 10);
    largeFont_ = Theme::check(hwnd_, L"Крупный шрифт интерфейса (вступит в силу после перезапуска)",
                              IDC_LARGE_FONT, 0, 0, 10, 10);
    autoSkipLabel_ = Theme::label(hwnd_, L"Отмечать дозу пропущенной, если нет отметки в течение:", 0, 0, 10, 10);
    autoSkip_ = Theme::combo(hwnd_, IDC_AUTOSKIP, 0, 0, 10, px(200));
    for (const wchar_t* s : {L"30 минут", L"1 часа", L"2 часов", L"3 часов", L"4 часов"})
        SendMessageW(autoSkip_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s));
    profilesBtn_ = Theme::button(hwnd_, L"Управление профилями…", IDC_PROFILES, 0, 0, 10, 10);
    setInfo_ = Theme::label(hwnd_, L"", 0, 0, 10, 10);

    placeholder_ = Theme::label(hwnd_, L"", 0, 0, 10, 10);
    showPage(kToday);
}

void MainWindow::layout() {
    RECT rc;
    GetClientRect(hwnd_, &rc);
    int W = rc.right, H = rc.bottom, m = px(20), hh = px(kHeader);
    int tx = px(170);
    for (int i = 0; i < 4; ++i) {
        MoveWindow(tabs_[i], tx, 0, px(130), hh, TRUE);
        tx += px(130);
    }
    MoveWindow(profileLabel_, W - px(300), px(21), px(80), px(24), TRUE);
    MoveWindow(profile_, W - px(215), px(17), px(195), px(300), TRUE);

    // «Сегодня»: плашка и карточки показателей рисуются в WM_PAINT.
    int y = hh + m;
    if (!banner_.empty()) {
        bannerRect_ = RECT{m, y, W - m, y + px(40)};
        MoveWindow(bannerClose_, W - m - px(100), y + px(5), px(92), px(30), TRUE);
        y += px(52);
    } else {
        bannerRect_ = RECT{};
    }
    int ch = px(84);
    int cw = (W - 2 * m - (kCards - 1) * px(16)) / kCards;
    for (int i = 0; i < kCards; ++i)
        cards_[i] = RECT{m + i * (cw + px(16)), y, m + i * (cw + px(16)) + cw, y + ch};
    y += ch + px(18);
    MoveWindow(todayTitle_, m, y, W - 2 * m, px(26), TRUE);
    y += px(30);
    int bh = px(38);
    MoveWindow(todayList_, m, y, W - 2 * m, H - y - bh - px(36), TRUE);
    int by = H - bh - px(20);
    MoveWindow(takeBtn_, m, by, px(150), bh, TRUE);
    MoveWindow(skipBtn_, m + px(160), by, px(150), bh, TRUE);
    MoveWindow(intakeBtn_, m + px(320), by, px(190), bh, TRUE);
    MoveWindow(todayHint_, m + px(530), by + px(9), W - m - px(550), px(24), TRUE);

    // «Препараты»
    y = hh + m;
    MoveWindow(search_, m, y, px(420), px(32), TRUE);
    MoveWindow(filter_, m + px(436), y + px(2), px(260), px(300), TRUE);
    MoveWindow(addBtn_, W - m - px(180), y - px(2), px(180), px(36), TRUE);
    y += px(50);
    MoveWindow(medList_, m, y, W - 2 * m, H - y - bh - px(70), TRUE);
    by = H - bh - px(54);
    MoveWindow(editBtn_, m, by, px(150), bh, TRUE);
    MoveWindow(pauseBtn_, m + px(160), by, px(150), bh, TRUE);
    MoveWindow(finishBtn_, m + px(320), by, px(150), bh, TRUE);
    MoveWindow(refillBtn_, m + px(480), by, px(190), bh, TRUE);
    MoveWindow(medFooter_, m, H - px(36), W - 2 * m, px(24), TRUE);

    // «Настройки»
    y = hh + m;
    MoveWindow(setTitle_, m, y, px(600), px(26), TRUE);
    y += px(40);
    MoveWindow(autostart_, m, y, px(700), px(28), TRUE);
    y += px(36);
    MoveWindow(largeFont_, m, y, px(700), px(28), TRUE);
    y += px(44);
    MoveWindow(autoSkipLabel_, m, y + px(4), px(430), px(24), TRUE);
    MoveWindow(autoSkip_, m + px(440), y, px(160), px(200), TRUE);
    y += px(50);
    MoveWindow(profilesBtn_, m, y, px(260), px(38), TRUE);
    y += px(58);
    MoveWindow(setInfo_, m, y, W - 2 * m, px(80), TRUE);

    MoveWindow(placeholder_, m, hh + m, W - 2 * m, px(60), TRUE);
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::showPage(int page) {
    page_ = page;
    for (int i = 0; i < 4; ++i)
        Theme::setButtonKind(tabs_[i], i == page ? Theme::ButtonKind::TabActive : Theme::ButtonKind::Tab);
    int todayShow = page == kToday ? SW_SHOW : SW_HIDE;
    for (HWND w : {todayTitle_, todayList_, takeBtn_, skipBtn_, intakeBtn_, todayHint_}) ShowWindow(w, todayShow);
    ShowWindow(bannerClose_, page == kToday && !banner_.empty() ? SW_SHOW : SW_HIDE);
    int medShow = page == kMedicines ? SW_SHOW : SW_HIDE;
    for (HWND w : {search_, filter_, addBtn_, medList_, editBtn_, pauseBtn_, finishBtn_, refillBtn_, medFooter_})
        ShowWindow(w, medShow);
    int setShow = page == kSettings ? SW_SHOW : SW_HIDE;
    for (HWND w : {setTitle_, autostart_, largeFont_, autoSkipLabel_, autoSkip_, profilesBtn_, setInfo_})
        ShowWindow(w, setShow);
    ShowWindow(placeholder_, page == kStats ? SW_SHOW : SW_HIDE);
    const wchar_t* titles[] = {L"PillTrack — сегодня", L"PillTrack — препараты", L"PillTrack — статистика",
                               L"PillTrack — настройки"};
    SetWindowTextW(hwnd_, titles[page]);
    if (page == kStats)
        Theme::setText(placeholder_, L"Статистика соблюдения курса и отчёт для врача (SYS-F-06, SYS-F-07) "
                                     L"реализуются в итерации 4 согласованного плана v3.");
    refreshAll();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void MainWindow::paint(HDC dc) {
    RECT rc;
    GetClientRect(hwnd_, &rc);
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    FillRect(mem, &rc, Theme::pageBrush());
    RECT header = {0, 0, rc.right, px(kHeader)};
    FillRect(mem, &header, Theme::navyBrush());
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, RGB(255, 255, 255));
    HGDIOBJ oldFont = SelectObject(mem, Theme::titleFont());
    RECT logo = {px(24), 0, px(170), px(kHeader)};
    DrawTextW(mem, L"PillTrack", -1, &logo, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(mem, oldFont);

    if (page_ == kToday) {
        if (!banner_.empty()) Theme::drawBanner(mem, bannerRect_, banner_);
        DateTime t = now();
        int total = 0, taken = 0;
        const Dose* next = nullptr;
        for (const Dose& d : doses_) {
            if (d.asNeeded) continue;
            ++total;
            if (d.status == DoseStatus::Taken) ++taken;
            if (!next && DoseRules::canTake(d.status) && d.plannedMinutes >= t.minutes - 120) next = &d;
        }
        std::wstring buy;
        int buyCount = 0;
        for (const Course* c : repo_.profileCourses(0, L"")) {
            const Medicine* m = repo_.medicine(c->medicineId);
            if (m && repo_.needsPurchase(m->id, t.date)) {
                if (buyCount++ == 0) buy = m->name;
            }
        }
        if (buyCount > 1) buy += L" и ещё " + std::to_wstring(buyCount - 1);
        Theme::drawCard(mem, cards_[0], L"Приёмов сегодня", std::to_wstring(taken) + L" из " + std::to_wstring(total),
                        Theme::kBlue);
        Theme::drawCard(mem, cards_[1], L"Следующий приём",
                        next ? TimeOfDay::format(next->plannedMinutes) + L" · " + next->medicine->name : L"нет",
                        Theme::kBlue);
        int weekTaken = 0, weekPlanned = 0;
        if (const Profile* p = repo_.currentProfile())
            repo_.adherence(p->id, t.date.addDays(-6), t.date, t, weekTaken, weekPlanned);
        int percent = weekPlanned ? (weekTaken * 100 + weekPlanned / 2) / weekPlanned : 100;
        Theme::drawCard(mem, cards_[2], L"Соблюдение за 7 дней",
                        weekPlanned ? std::to_wstring(percent) + L" % доз принято" : L"нет данных",
                        percent >= 90 ? Theme::kGreen : (percent >= 70 ? Theme::kOrange : Theme::kRed));
        Theme::drawCard(mem, cards_[3], L"Заканчивается", buyCount ? buy : L"запаса хватает",
                        buyCount ? Theme::kOrange : Theme::kGreen);
    }
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// --------------------------------------------------------------------------- данные

void MainWindow::onDataChanged() {
    // Модель сообщила об изменении: сохранить данные и обновить представление.
    repo_.setLastSeen(now().stamp());
    if (!storage_.save(repo_) && !saveFailed_) {
        saveFailed_ = true;
        MessageBoxW(hwnd_, L"Не удалось сохранить данные. Проверьте доступ к папке %LOCALAPPDATA%\\PillTrack.",
                    L"PillTrack", MB_OK | MB_ICONERROR);
    }
    if (hwnd_) refreshAll();
}

void MainWindow::refreshAll() {
    if (!todayList_) return;
    refreshProfiles();
    if (page_ == kToday) refreshToday();
    if (page_ == kMedicines) refreshMedicines();
    if (page_ == kSettings) refreshSettings();
}

void MainWindow::refreshProfiles() {
    SendMessageW(profile_, CB_RESETCONTENT, 0, 0);
    int sel = 0, i = 0;
    for (const Profile& p : repo_.profiles()) {
        SendMessageW(profile_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(p.name.c_str()));
        if (repo_.currentProfile() && p.id == repo_.currentProfile()->id) sel = i;
        ++i;
    }
    SendMessageW(profile_, CB_SETCURSEL, sel, 0);
}

void MainWindow::refreshToday() {
    DateTime t = now();
    int keepSel = selectedRow(todayList_);
    doses_ = repo_.todayDoses(t.date);
    Theme::setText(todayTitle_, L"Расписание на " + t.date.toString() + L", " + weekdayName(t.date.weekday()));
    SendMessageW(todayList_, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(todayList_);
    for (size_t i = 0; i < doses_.size(); ++i) {
        const Dose& d = doses_[i];
        int row = static_cast<int>(i);
        setItem(todayList_, row, 0, d.asNeeded ? L"—" : TimeOfDay::format(d.plannedMinutes), row);
        setItem(todayList_, row, 1, d.medicine->title());
        setItem(todayList_, row, 2, Quantity::toText(d.amount) + L" " + unitName(d.medicine->form));
        setItem(todayList_, row, 3, instructionName(d.course->instruction));
        setItem(todayList_, row, 4, statusText(d));
    }
    if (keepSel >= 0 && keepSel < static_cast<int>(doses_.size()))
        ListView_SetItemState(todayList_, keepSel, LVIS_SELECTED, LVIS_SELECTED);
    SendMessageW(todayList_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(todayList_, nullptr, TRUE);
    for (int i = 0; i < kCards; ++i) InvalidateRect(hwnd_, &cards_[i], FALSE);
}

void MainWindow::refreshMedicines() {
    Date today = now().date;
    int filter = static_cast<int>(SendMessageW(filter_, CB_GETCURSEL, 0, 0));
    auto list = repo_.profileCourses(filter < 0 ? 0 : filter, Validator::trim(Theme::getText(search_)));
    courseRows_.clear();
    SendMessageW(medList_, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(medList_);
    int row = 0;
    for (const Course* c : list) {
        const Medicine* m = repo_.medicine(c->medicineId);
        courseRows_.push_back(c->id);
        Date last;
        bool found = c->state != CourseState::Finished && repo_.forecast(m->id, today, last);
        setItem(medList_, row, 0, m->title(), c->id);
        setItem(medList_, row, 1, Quantity::toText(c->amount) + L" " + unitName(m->form));
        setItem(medList_, row, 2, schemeText(*c));
        setItem(medList_, row, 3, c->timesText());
        setItem(medList_, row, 4, c->periodText());
        setItem(medList_, row, 5, Quantity::toText(m->stock) + L" " + unitName(m->form));
        setItem(medList_, row, 6, found ? last.toString() : L"—");
        setItem(medList_, row, 7, instructionName(c->instruction));
        ++row;
    }
    SendMessageW(medList_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(medList_, nullptr, TRUE);
    int all = static_cast<int>(repo_.profileCourses(2, L"").size());
    int finished = static_cast<int>(repo_.profileCourses(1, L"").size());
    Theme::setText(medFooter_, L"Показано " + std::to_wstring(row) + L" из " + std::to_wstring(all) +
                                   L" · завершённых курсов: " + std::to_wstring(finished) +
                                   L" · оранжевым выделен запас, которого хватит меньше чем на срок напоминания о покупке");
}

void MainWindow::refreshSettings() {
    const Settings& s = repo_.settings();
    SendMessageW(autostart_, BM_SETCHECK, Autostart::isEnabled() ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(largeFont_, BM_SETCHECK, s.largeFont ? BST_CHECKED : BST_UNCHECKED, 0);
    int sel = 2;
    for (int i = 0; i < 5; ++i) if (kAutoSkipValues[i] == s.autoSkipMinutes) sel = i;
    SendMessageW(autoSkip_, CB_SETCURSEL, sel, 0);
    Theme::setText(setInfo_, L"Профилей: " + std::to_wstring(repo_.profiles().size()) + L" из " +
                                 std::to_wstring(PillRepository::kMaxProfiles) + L".\nДанные хранятся локально: " +
                                 storage_.dir() + L"\nНапоминание повторяется через 10 минут, не более 3 раз; "
                                 L"закрытие окна сворачивает PillTrack в область уведомлений.");
}

void MainWindow::applySettings() {
    Settings s = repo_.settings();
    bool wantAutostart = SendMessageW(autostart_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (wantAutostart != Autostart::isEnabled() && !Autostart::setEnabled(wantAutostart))
        MessageBoxW(hwnd_, L"Не удалось изменить автозапуск.", L"PillTrack", MB_OK | MB_ICONWARNING);
    s.autostart = Autostart::isEnabled();
    bool large = SendMessageW(largeFont_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (large != s.largeFont)
        MessageBoxW(hwnd_, L"Размер шрифта изменится после перезапуска PillTrack.", L"PillTrack",
                    MB_OK | MB_ICONINFORMATION);
    s.largeFont = large;
    int sel = static_cast<int>(SendMessageW(autoSkip_, CB_GETCURSEL, 0, 0));
    if (sel >= 0 && sel < 5) s.autoSkipMinutes = kAutoSkipValues[sel];
    repo_.setSettings(s);
}

void MainWindow::showMissedOnStart(const DateTime& lastSeen) {
    DateTime t = now();
    DateTime from = lastSeen;
    DateTime dayAgo = t.addMinutes(-24 * 60);
    if (lastSeen.stamp() <= 0 || from.stamp() < dayAgo.stamp()) from = dayAgo;
    auto missed = repo_.missedSince(from, t);
    if (missed.empty()) return;
    std::wstring names;
    for (size_t i = 0; i < missed.size() && i < 3; ++i)
        names += (i ? L", " : L"") + missed[i].medicine->name + L" " + TimeOfDay::format(missed[i].plannedMinutes);
    if (missed.size() > 3) names += L" …";
    banner_ = L"Пока PillTrack был закрыт, без отметки остались дозы: " + std::to_wstring(missed.size()) +
              L" (" + names + L"). Проверьте отметки — их можно исправить в течение 24 часов.";
    layout();
    showPage(page_);
}

// --------------------------------------------------------------------------- трей и напоминания

void MainWindow::hideToTray() {
    ShowWindow(hwnd_, SW_HIDE);
    if (!trayHintShown_) {
        tray_.balloon(L"PillTrack работает в фоне",
                      L"Напоминания о приёме продолжат приходить. Выход — через меню значка.");
        trayHintShown_ = true;
    }
}

void MainWindow::restoreFromTray() {
    ShowWindow(hwnd_, SW_SHOW);
    if (IsIconic(hwnd_)) ShowWindow(hwnd_, SW_RESTORE);
    SetForegroundWindow(hwnd_);
    refreshAll();
}

void MainWindow::onTimer() {
    DateTime t = now();
    // Автоматическая отметка просроченных доз (REQ-FUNC-008).
    if (repo_.applyAutoSkip(t) == 0 && page_ == kToday && IsWindowVisible(hwnd_)) refreshToday();
    if (t.stamp() != lastSavedMinute_) {
        lastSavedMinute_ = t.stamp();
        repo_.setLastSeen(t.stamp());
        storage_.save(repo_);
    }
    checkPurchases(t);
    checkReminders(t);
}

void MainWindow::checkPurchases(const DateTime& t) {
    // Напоминание о покупке — один раз в день (REQ-FUNC-013).
    if (purchaseNoticeDay_ == t.date || t.minutes < 9 * 60) return;
    std::wstring names;
    int n = 0;
    for (const Medicine& m : repo_.medicines()) {
        if (!repo_.needsPurchase(m.id, t.date)) continue;
        if (n++ < 3) names += (names.empty() ? L"" : L", ") + m.name;
    }
    purchaseNoticeDay_ = t.date;
    if (n > 0) tray_.balloon(L"Пора купить препараты", names + (n > 3 ? L" и др." : L"") + L" — запас заканчивается.");
}

void MainWindow::checkReminders(const DateTime& t) {
    if (reminderOpen_) return;
    std::vector<Dose> due = repo_.dueDoses(t);
    for (const Dose& d : due) {
        ReminderState& st = reminded_[doseKey(d)];
        bool first = st.count == 0;
        bool repeat = st.count > 0 && st.count < DoseRules::kMaxRepeats &&
                      t.stamp() - st.lastShown >= DoseRules::kRepeatMinutes;
        if (!first && !repeat) continue;

        // Дозы того же профиля с тем же временем объединяются в одно напоминание (REQ-FUNC-005).
        int profileId = d.medicine->profileId;
        long long when = d.status == DoseStatus::Snoozed ? d.snoozeUntil.stamp() : d.planned().stamp();
        std::vector<Dose> group;
        for (const Dose& x : due) {
            long long w = x.status == DoseStatus::Snoozed ? x.snoozeUntil.stamp() : x.planned().stamp();
            if (x.medicine->profileId != profileId || w != when) continue;
            ReminderState& xs = reminded_[doseKey(x)];
            if (xs.count >= DoseRules::kMaxRepeats) continue;
            xs.count++;
            xs.lastShown = t.stamp();
            group.push_back(x);
        }
        if (group.empty()) continue;
        const Profile* p = repo_.profile(profileId);
        std::wstring profileName = p ? p->name : L"";
        std::wstring names;
        for (size_t i = 0; i < group.size(); ++i) names += (i ? L", " : L"") + group[i].medicine->title();
        tray_.balloon(L"Время приёма " + TimeOfDay::format(group.front().plannedMinutes) + L" · " + profileName,
                      names);

        reminderOpen_ = true;
        ReminderDialog dlg(group, profileName, repo_.settings().autoSkipMinutes);
        ReminderDialog::Result r = dlg.show(hwnd_);
        reminderOpen_ = false;
        DateTime n = now();
        for (const Dose& x : group) {
            int cid = x.course->id;
            switch (r) {
                case ReminderDialog::Result::Taken: repo_.markTaken(cid, x.date, x.plannedMinutes, n); break;
                case ReminderDialog::Result::Snooze:
                    repo_.snooze(cid, x.date, x.plannedMinutes, dlg.snoozeMinutes(), n);
                    break;
                case ReminderDialog::Result::Skip: repo_.markSkipped(cid, x.date, x.plannedMinutes, n); break;
                case ReminderDialog::Result::Later: break;
            }
        }
        return;   // одно окно за раз; следующие группы — при следующем срабатывании таймера
    }
}

// --------------------------------------------------------------------------- действия

const Dose* MainWindow::selectedDose() const {
    int row = selectedRow(todayList_);
    return (row >= 0 && row < static_cast<int>(doses_.size())) ? &doses_[row] : nullptr;
}

const Course* MainWindow::selectedCourse() const {
    int row = selectedRow(medList_);
    return (row >= 0 && row < static_cast<int>(courseRows_.size())) ? repo_.course(courseRows_[row]) : nullptr;
}

void MainWindow::markSelected(bool taken) {
    const Dose* d = selectedDose();
    if (!d) {
        MessageBoxW(hwnd_, L"Выберите дозу в расписании.", L"PillTrack", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (d->asNeeded) {
        MessageBoxW(hwnd_, L"Разовый приём уже отмечен.", L"PillTrack", MB_OK | MB_ICONINFORMATION);
        return;
    }
    DateTime t = now();
    if (d->planned().stamp() > t.stamp() + 60 && taken) {
        if (MessageBoxW(hwnd_, L"Время приёма ещё не наступило. Отметить дозу как принятую сейчас?",
                        L"PillTrack", MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
    }
    int cid = d->course->id, planned = d->plannedMinutes;
    Date day = d->date;
    bool ok = taken ? repo_.markTaken(cid, day, planned, t) : repo_.markSkipped(cid, day, planned, t);
    if (!ok)
        MessageBoxW(hwnd_, L"Отметку нельзя изменить: доза уже отмечена так же или прошло больше 24 часов.",
                    L"PillTrack", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::addIntake() {
    std::vector<std::pair<int, std::wstring>> items;
    for (const Course* c : repo_.profileCourses(0, L""))
        if (c->scheme == Scheme::AsNeeded && c->state == CourseState::Active)
            items.push_back({c->id, repo_.medicine(c->medicineId)->title()});
    if (items.empty()) {
        MessageBoxW(hwnd_, L"Нет препаратов со схемой «по необходимости». Добавьте курс на вкладке «Препараты».",
                    L"PillTrack", MB_OK | MB_ICONINFORMATION);
        return;
    }
    IntakeDialog dlg(items, now());
    if (dlg.show(hwnd_)) repo_.addIntake(dlg.courseId(), dlg.amount(), dlg.when());
}

void MainWindow::editCourse(bool isNew) {
    Medicine m;
    Course c;
    if (isNew) {
        c.start = now().date;
        c.times = {8 * 60};
    } else {
        const Course* sel = selectedCourse();
        if (!sel) {
            MessageBoxW(hwnd_, L"Выберите курс в списке.", L"PillTrack", MB_OK | MB_ICONINFORMATION);
            return;
        }
        c = *sel;
        m = *repo_.medicine(sel->medicineId);
    }
    CourseDialog dlg(m, c, now().date);
    if (!dlg.show(hwnd_, isNew)) return;
    if (isNew) repo_.addCourse(m, c);
    else repo_.updateCourse(m, c);
}

void MainWindow::pauseOrResume() {
    const Course* c = selectedCourse();
    if (!c) {
        MessageBoxW(hwnd_, L"Выберите курс в списке.", L"PillTrack", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (c->state == CourseState::Paused) {
        repo_.resumeCourse(c->id);
        return;
    }
    if (c->state == CourseState::Finished) return;
    PauseDialog dlg(now().date);
    if (dlg.show(hwnd_, repo_.medicine(c->medicineId)->title()))
        repo_.pauseCourse(c->id, dlg.until(), dlg.openEnded());
}

void MainWindow::finishCourse() {
    const Course* c = selectedCourse();
    if (!c || c->state == CourseState::Finished) return;
    std::wstring q = L"Завершить курс «" + repo_.medicine(c->medicineId)->title() +
                     L"»? Дозы с завтрашнего дня планироваться не будут.";
    if (MessageBoxW(hwnd_, q.c_str(), L"PillTrack", MB_YESNO | MB_ICONQUESTION) == IDYES)
        repo_.finishCourse(c->id, now().date.addDays(1));
}

void MainWindow::refillSelected() {
    const Course* c = selectedCourse();
    if (!c) {
        MessageBoxW(hwnd_, L"Выберите препарат в списке.", L"PillTrack", MB_OK | MB_ICONINFORMATION);
        return;
    }
    RefillDialog dlg(*repo_.medicine(c->medicineId));
    if (dlg.show(hwnd_)) repo_.refill(c->medicineId, dlg.quarters());
}

void MainWindow::onCommand(int id, int code) {
    if (id >= IDC_TAB && id < IDC_TAB + 4) {
        showPage(id - IDC_TAB);
        return;
    }
    switch (id) {
        case IDC_PROFILE:
            if (code == CBN_SELCHANGE) {
                int sel = static_cast<int>(SendMessageW(profile_, CB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel < static_cast<int>(repo_.profiles().size()))
                    repo_.setCurrentProfile(repo_.profiles()[sel].id);
            }
            break;
        case IDC_TAKE: markSelected(true); break;
        case IDC_SKIP: markSelected(false); break;
        case IDC_INTAKE: addIntake(); break;
        case IDC_BANNER_CLOSE:
            banner_.clear();
            ShowWindow(bannerClose_, SW_HIDE);
            layout();
            break;
        case IDC_ADD: editCourse(true); break;
        case IDC_EDIT: editCourse(false); break;
        case IDC_PAUSE: pauseOrResume(); break;
        case IDC_FINISH: finishCourse(); break;
        case IDC_REFILL: refillSelected(); break;
        case IDC_SEARCH:
            if (code == EN_CHANGE) refreshMedicines();
            break;
        case IDC_FILTER:
            if (code == CBN_SELCHANGE) refreshMedicines();
            break;
        case IDC_AUTOSTART:
        case IDC_LARGE_FONT:
            if (code == BN_CLICKED) applySettings();
            break;
        case IDC_AUTOSKIP:
            if (code == CBN_SELCHANGE) applySettings();
            break;
        case IDC_PROFILES: {
            ProfilesDialog dlg(repo_);
            dlg.show(hwnd_);
            refreshAll();
            break;
        }
        case TrayIcon::kMenuOpen: restoreFromTray(); break;
        case TrayIcon::kMenuToday:
            restoreFromTray();
            showPage(kToday);
            break;
        case TrayIcon::kMenuExit: DestroyWindow(hwnd_); break;
    }
}

LRESULT MainWindow::onNotify(NMHDR* hdr) {
    if (hdr->idFrom == IDC_MED_LIST && hdr->code == LVN_ITEMCHANGED) {
        const Course* c = selectedCourse();
        Theme::setText(pauseBtn_, c && c->state == CourseState::Paused ? L"Возобновить" : L"Пауза");
        EnableWindow(finishBtn_, c && c->state != CourseState::Finished);
        return 0;
    }
    if (hdr->idFrom == IDC_MED_LIST && hdr->code == NM_DBLCLK) {
        editCourse(false);
        return 0;
    }
    if (hdr->code == NM_CUSTOMDRAW && (hdr->idFrom == IDC_TODAY_LIST || hdr->idFrom == IDC_MED_LIST)) {
        auto* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(hdr);
        if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) return CDRF_NOTIFYSUBITEMDRAW;
        if (cd->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) {
            size_t i = static_cast<size_t>(cd->nmcd.dwItemSpec);
            cd->clrText = Theme::kText;
            if (hdr->idFrom == IDC_TODAY_LIST && cd->iSubItem == 4 && i < doses_.size()) {
                // Цвет статуса дозы: принято — зелёный, отложено — оранжевый, пропущено — красный.
                switch (doses_[i].status) {
                    case DoseStatus::Taken: cd->clrText = Theme::kGreen; break;
                    case DoseStatus::Snoozed: cd->clrText = Theme::kOrange; break;
                    case DoseStatus::Skipped: cd->clrText = Theme::kRed; break;
                    default: cd->clrText = Theme::kMuted; break;
                }
            }
            if (hdr->idFrom == IDC_MED_LIST && (cd->iSubItem == 5 || cd->iSubItem == 6) && i < courseRows_.size()) {
                // Запас, которого хватит меньше чем на срок напоминания о покупке (REQ-FUNC-013).
                const Course* c = repo_.course(courseRows_[i]);
                if (c && c->state != CourseState::Finished && repo_.needsPurchase(c->medicineId, now().date))
                    cd->clrText = Theme::kOrange;
            }
            return CDRF_NEWFONT;
        }
    }
    return 0;
}
