// main.cpp — точка входа PillTrack: загрузка данных, создание главного окна, цикл сообщений.
#include "FileStorage.h"
#include "MainWindow.h"
#include "PillRepository.h"
#include "Theme.h"

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    // Один экземпляр приложения: повторный запуск выводит на передний план уже открытое окно.
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"PillTrack.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND w = FindWindowW(L"PillTrackMain", nullptr)) {
            ShowWindow(w, SW_RESTORE);
            SetForegroundWindow(w);
        }
        return 0;
    }

    INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    // Папку данных можно переопределить ключом --data <папка> (используется при проверке).
    std::wstring dir = FileStorage::defaultDir();
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    bool startInTray = false;
    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        if (a == L"--data" && i + 1 < argc) dir = argv[++i];
        else if (a == L"--tray") startInTray = true;   // запуск из автозагрузки Windows
    }
    LocalFree(argv);

    FileStorage storage(dir);
    PillRepository repo;
    bool loaded = storage.exists() && storage.load(repo);
    if (storage.exists() && !loaded)
        MessageBoxW(nullptr, L"Файлы данных повреждены. Будут загружены демонстрационные данные.",
                    L"PillTrack", MB_OK | MB_ICONWARNING);

    Theme::init(loaded && repo.settings().largeFont ? 1.25 : 1.0);
    MainWindow window(repo, storage);
    long long lastSeen = repo.settings().lastSeen;
    if (!window.create(inst, show, startInTray)) return 1;
    if (!loaded) FileStorage::fillDemo(repo, MainWindow::now().date);   // оповещение сохранит файлы
    repo.applyAutoSkip(MainWindow::now());
    if (loaded) window.showMissedOnStart(DateTime::fromStamp(lastSeen));
    window.onDataChanged();

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    Theme::release();
    ReleaseMutex(mutex);
    CloseHandle(mutex);
    return 0;
}
