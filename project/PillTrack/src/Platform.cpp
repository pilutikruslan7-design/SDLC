// Platform.cpp — реализация значка в области уведомлений и автозапуска.
#include "Platform.h"

#include <shellapi.h>

#include <cwchar>

namespace {
const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* kValue = L"PillTrack";

void copyText(wchar_t* dst, size_t size, const std::wstring& src) {
    wcsncpy(dst, src.c_str(), size - 1);
    dst[size - 1] = 0;
}
}  // namespace

bool TrayIcon::add(HWND owner, HICON icon, const std::wstring& tip) {
    data_.cbSize = sizeof(data_);
    data_.hWnd = owner;
    data_.uID = 1;
    data_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    data_.uCallbackMessage = kMessage;
    data_.hIcon = icon;
    copyText(data_.szTip, ARRAYSIZE(data_.szTip), tip);
    added_ = Shell_NotifyIconW(NIM_ADD, &data_) != FALSE;
    return added_;
}

void TrayIcon::remove() {
    if (added_) Shell_NotifyIconW(NIM_DELETE, &data_);
    added_ = false;
}

void TrayIcon::balloon(const std::wstring& title, const std::wstring& text) {
    if (!added_) return;
    data_.uFlags = NIF_INFO;
    data_.dwInfoFlags = NIIF_INFO;
    copyText(data_.szInfoTitle, ARRAYSIZE(data_.szInfoTitle), title);
    copyText(data_.szInfo, ARRAYSIZE(data_.szInfo), text);
    Shell_NotifyIconW(NIM_MODIFY, &data_);
}

void TrayIcon::setTip(const std::wstring& tip) {
    if (!added_) return;
    data_.uFlags = NIF_TIP;
    copyText(data_.szTip, ARRAYSIZE(data_.szTip), tip);
    Shell_NotifyIconW(NIM_MODIFY, &data_);
}

void TrayIcon::showMenu() {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, kMenuOpen, L"Открыть PillTrack");
    AppendMenuW(menu, MF_STRING, kMenuToday, L"Сегодня");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuExit, L"Выход");
    SetMenuDefaultItem(menu, kMenuOpen, FALSE);
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(data_.hWnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, data_.hWnd, nullptr);
    PostMessageW(data_.hWnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

namespace Autostart {

bool isEnabled() {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return false;
    LONG r = RegQueryValueExW(key, kValue, nullptr, nullptr, nullptr, nullptr);
    RegCloseKey(key);
    return r == ERROR_SUCCESS;
}

bool setEnabled(bool enabled) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) return false;
    LONG r;
    if (enabled) {
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        // Ключ --tray: при автозапуске окно не показывается, приложение сразу сворачивается в трей.
        std::wstring cmd = L"\"" + std::wstring(exe) + L"\" --tray";
        r = RegSetValueExW(key, kValue, 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()),
                           static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        r = RegDeleteValueW(key, kValue);
        if (r == ERROR_FILE_NOT_FOUND) r = ERROR_SUCCESS;
    }
    RegCloseKey(key);
    return r == ERROR_SUCCESS;
}

}  // namespace Autostart
