// Platform.h — службы Windows: значок в области уведомлений, всплывающие уведомления, автозапуск.
// Изолирует вызовы Shell_NotifyIcon и реестра от остального кода (ADR-0004).
#pragma once

#include <windows.h>

#include <string>

// Значок PillTrack в области уведомлений (REQ-INT-002, REQ-FUNC-017).
class TrayIcon {
public:
    static const UINT kMessage = WM_APP + 1;   // сообщение от значка главному окну
    static const UINT kMenuOpen = 40001;
    static const UINT kMenuExit = 40002;
    static const UINT kMenuToday = 40003;

    bool add(HWND owner, HICON icon, const std::wstring& tip);
    void remove();
    // Всплывающее уведомление Windows с заголовком и текстом.
    void balloon(const std::wstring& title, const std::wstring& text);
    void setTip(const std::wstring& tip);
    // Контекстное меню значка: «Открыть PillTrack», «Сегодня», «Выход».
    void showMenu();
    bool visible() const { return added_; }

private:
    NOTIFYICONDATAW data_ = {};
    bool added_ = false;
};

// Запуск вместе с Windows через ключ HKCU\Software\Microsoft\Windows\CurrentVersion\Run.
namespace Autostart {
bool isEnabled();
bool setEnabled(bool enabled);
}
