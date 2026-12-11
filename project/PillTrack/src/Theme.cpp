// Theme.cpp — кисти, шрифты, отрисовка кнопок и карточек, модальные окна.
#include "Theme.h"

#include <commctrl.h>

namespace {
HBRUSH gPage = nullptr, gCard = nullptr, gNavy = nullptr;
HFONT gFont = nullptr, gBold = nullptr, gTitle = nullptr, gBig = nullptr;
double gScale = 1.0;
const wchar_t* kKindProp = L"PillTrackButtonKind";

HFONT makeFont(int height, int weight) {
    return CreateFontW(-static_cast<int>(height * gScale + 0.5), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
}

void fill(HDC dc, const RECT& r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

void frame(HDC dc, const RECT& r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FrameRect(dc, &r, b);
    DeleteObject(b);
}
}  // namespace

namespace Theme {

void init(double scale) {
    gScale = scale;
    gPage = CreateSolidBrush(kPage);
    gCard = CreateSolidBrush(kCard);
    gNavy = CreateSolidBrush(kNavy);
    gFont = makeFont(15, FW_NORMAL);
    gBold = makeFont(15, FW_SEMIBOLD);
    gTitle = makeFont(24, FW_SEMIBOLD);
    gBig = makeFont(22, FW_SEMIBOLD);
}

void release() {
    DeleteObject(gPage); DeleteObject(gCard); DeleteObject(gNavy);
    DeleteObject(gFont); DeleteObject(gBold); DeleteObject(gTitle); DeleteObject(gBig);
}

double scale() { return gScale; }
int px(int value) { return static_cast<int>(value * gScale + 0.5); }

HBRUSH pageBrush() { return gPage; }
HBRUSH cardBrush() { return gCard; }
HBRUSH navyBrush() { return gNavy; }
HFONT uiFont() { return gFont; }
HFONT boldFont() { return gBold; }
HFONT titleFont() { return gTitle; }
HFONT bigFont() { return gBig; }

void setButtonKind(HWND button, ButtonKind kind) {
    SetPropW(button, kKindProp, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(kind) + 1));
    InvalidateRect(button, nullptr, TRUE);
}

void drawButton(const DRAWITEMSTRUCT* dis) {
    auto kind = static_cast<ButtonKind>(reinterpret_cast<INT_PTR>(GetPropW(dis->hwndItem, kKindProp)) - 1);
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    bool focused = (dis->itemState & ODS_FOCUS) != 0;
    RECT r = dis->rcItem;
    wchar_t text[128];
    GetWindowTextW(dis->hwndItem, text, 128);
    SetBkMode(dis->hDC, TRANSPARENT);
    HGDIOBJ old = SelectObject(dis->hDC, gBold);

    if (kind == ButtonKind::Tab || kind == ButtonKind::TabActive) {
        fill(dis->hDC, r, pressed ? kNavyLight : kNavy);
        SetTextColor(dis->hDC, kind == ButtonKind::TabActive ? RGB(255, 255, 255) : RGB(190, 202, 216));
        DrawTextW(dis->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (kind == ButtonKind::TabActive) {
            RECT u = {r.left + px(8), r.bottom - px(4), r.right - px(8), r.bottom};
            fill(dis->hDC, u, RGB(110, 168, 254));
        }
    } else {
        bool primary = kind == ButtonKind::Primary;
        COLORREF bg = primary ? (pressed ? kBlueDark : kBlue) : (pressed ? RGB(232, 236, 242) : kCard);
        if (disabled) bg = primary ? RGB(150, 180, 230) : RGB(240, 242, 245);
        fill(dis->hDC, r, bg);
        frame(dis->hDC, r, primary ? (disabled ? bg : kBlueDark) : kBorder);
        SetTextColor(dis->hDC, primary ? RGB(255, 255, 255) : (disabled ? RGB(170, 176, 184) : kText));
        if (pressed) OffsetRect(&r, 1, 1);
        DrawTextW(dis->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (focused) {
            RECT f = dis->rcItem;
            InflateRect(&f, -3, -3);
            DrawFocusRect(dis->hDC, &f);
        }
    }
    SelectObject(dis->hDC, old);
}

LRESULT handleCtlColor(UINT msg, WPARAM wParam, LPARAM) {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, kText);
    if (msg == WM_CTLCOLORSTATIC) {
        SetBkColor(dc, kPage);
        return reinterpret_cast<LRESULT>(gPage);
    }
    SetBkColor(dc, kCard);
    return reinterpret_cast<LRESULT>(gCard);
}

void drawCard(HDC dc, const RECT& r, const std::wstring& caption, const std::wstring& value,
              COLORREF accent) {
    fill(dc, r, kCard);
    frame(dc, r, kBorder);
    RECT bar = {r.left, r.top, r.left + px(5), r.bottom};
    fill(dc, bar, accent);
    SetBkMode(dc, TRANSPARENT);
    RECT t = {r.left + px(18), r.top + px(10), r.right - px(8), r.top + px(34)};
    HGDIOBJ old = SelectObject(dc, gFont);
    SetTextColor(dc, kMuted);
    DrawTextW(dc, caption.c_str(), -1, &t, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    RECT v = {r.left + px(18), r.top + px(34), r.right - px(8), r.bottom - px(6)};
    SelectObject(dc, gBig);
    SetTextColor(dc, accent == kBlue ? kText : accent);
    DrawTextW(dc, value.c_str(), -1, &v, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, old);
}

void drawBanner(HDC dc, const RECT& r, const std::wstring& text) {
    fill(dc, r, kBanner);
    RECT bar = {r.left, r.top, r.left + px(5), r.bottom};
    fill(dc, bar, kOrange);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, kText);
    RECT t = {r.left + px(18), r.top, r.right - px(8), r.bottom};
    HGDIOBJ old = SelectObject(dc, gFont);
    DrawTextW(dc, text.c_str(), -1, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, old);
}

HWND label(HWND parent, const wchar_t* text, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
    return c;
}

HWND edit(HWND parent, int id, int x, int y, int w, int h, DWORD extraStyle) {
    HWND c = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | extraStyle,
                             x, y, w, h, parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
    return c;
}

HWND button(HWND parent, const wchar_t* text, int id, int x, int y, int w, int h, ButtonKind kind) {
    HWND c = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                             x, y, w, h, parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(gBold), TRUE);
    setButtonKind(c, kind);
    return c;
}

HWND combo(HWND parent, int id, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(0, L"COMBOBOX", L"",
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                             x, y, w, h, parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
    return c;
}

HWND check(HWND parent, const wchar_t* text, int id, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                             x, y, w, h, parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
    return c;
}

HWND listView(HWND parent, int id, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
                                 LVS_SHOWSELALWAYS,
                             x, y, w, h, parent,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
    ListView_SetExtendedListViewStyle(c, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    return c;
}

void addColumn(HWND list, int index, const wchar_t* title, int width) {
    LVCOLUMNW col = {};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.pszText = const_cast<wchar_t*>(title);
    col.cx = px(width);
    ListView_InsertColumn(list, index, &col);
}

std::wstring getText(HWND h) {
    int n = GetWindowTextLengthW(h);
    std::wstring s(n, L'\0');
    if (n > 0) GetWindowTextW(h, &s[0], n + 1);
    return s;
}

void setText(HWND h, const std::wstring& s) { SetWindowTextW(h, s.c_str()); }

}  // namespace Theme

// ---------------------------------------------------------------------------
// ModalDialog

bool ModalDialog::run(HWND owner, const wchar_t* title, int width, int height) {
    static bool registered = false;
    HINSTANCE inst = GetModuleHandleW(nullptr);
    if (!registered) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
        wc.hbrBackground = Theme::pageBrush();
        wc.lpszClassName = L"PillTrackDialog";
        RegisterClassW(&wc);
        registered = true;
    }
    RECT ownerRect;
    GetWindowRect(owner, &ownerRect);
    RECT wr = {0, 0, Theme::px(width), Theme::px(height)};
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRect(&wr, style, FALSE);
    int w = wr.right - wr.left, h = wr.bottom - wr.top;
    bool ownerHidden = !IsWindowVisible(owner) || IsIconic(owner);
    if (ownerHidden) SystemParametersInfoW(SPI_GETWORKAREA, 0, &ownerRect, 0);   // окно в трее: по центру экрана
    int x = ownerRect.left + ((ownerRect.right - ownerRect.left) - w) / 2;
    int y = ownerRect.top + ((ownerRect.bottom - ownerRect.top) - h) / 2;
    if (y < 0) y = 0;

    done_ = false;
    accepted_ = false;
    CreateWindowExW(WS_EX_DLGMODALFRAME | (ownerHidden ? WS_EX_TOPMOST : 0), L"PillTrackDialog", title, style, x, y, w, h, owner,
                    nullptr, inst, this);
    EnableWindow(owner, FALSE);
    ShowWindow(hwnd_, SW_SHOW);
    SetForegroundWindow(hwnd_);

    MSG msg;
    while (!done_ && GetMessageW(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hwnd_, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(owner, TRUE);
    if (!ownerHidden) SetForegroundWindow(owner);
    DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    return accepted_;
}

void ModalDialog::close(bool accepted) {
    accepted_ = accepted;
    done_ = true;
}

void ModalDialog::warn(const wchar_t* text) const {
    MessageBoxW(hwnd_, text, L"PillTrack — проверка данных", MB_OK | MB_ICONWARNING);
}

LRESULT CALLBACK ModalDialog::proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    ModalDialog* self = reinterpret_cast<ModalDialog*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (msg) {
        case WM_NCCREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<ModalDialog*>(cs->lpCreateParams);
            self->hwnd_ = h;
            SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            break;
        }
        case WM_CREATE:
            self->onCreate();
            return 0;
        case WM_COMMAND:
            if (self) self->onCommand(LOWORD(wp), HIWORD(wp));
            return 0;
        case WM_DRAWITEM:
            Theme::drawButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp));
            return TRUE;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
            return Theme::handleCtlColor(msg, wp, lp);
        case WM_CLOSE:
            if (self) self->close(false);
            return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}
