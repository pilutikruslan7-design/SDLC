// MainWindow.h — главное окно PillTrack: вкладки «Сегодня», «Препараты», «Статистика», «Настройки».
// Представление и контроллер архитектуры MVC с активной моделью (ADR-0003).
#pragma once

#include "FileStorage.h"
#include "PillRepository.h"
#include "Platform.h"

#include <windows.h>

#include <map>
#include <vector>

class MainWindow : public IPillListener {
public:
    MainWindow(PillRepository& repo, FileStorage& storage) : repo_(repo), storage_(storage) {}
    // startInTray — запуск из автозагрузки: окно не показывается, работает значок в трее.
    bool create(HINSTANCE inst, int show, bool startInTray);
    void onDataChanged() override;
    // Плашка о дозах, пропущенных пока приложение было закрыто (REQ-FUNC-021).
    void showMissedOnStart(const DateTime& lastSeen);

    static DateTime now();

private:
    enum Page { kToday = 0, kMedicines = 1, kStats = 2, kSettings = 3 };

    // Учёт показанных напоминаний: повтор через 10 мин, не более 3 раз (REQ-FUNC-005).
    struct ReminderState {
        long long lastShown = 0;
        int count = 0;
    };

    static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);
    void createControls();
    void layout();
    void showPage(int page);
    void paint(HDC dc);
    void onCommand(int id, int code);
    LRESULT onNotify(NMHDR* hdr);

    void refreshAll();
    void refreshProfiles();
    void refreshToday();
    void refreshMedicines();
    void refreshSettings();

    const Dose* selectedDose() const;
    const Course* selectedCourse() const;
    void markSelected(bool taken);
    void addIntake();
    void editCourse(bool isNew);
    void pauseOrResume();
    void finishCourse();
    void refillSelected();

    void onTimer();
    void checkReminders(const DateTime& t);
    void checkPurchases(const DateTime& t);
    void restoreFromTray();
    void hideToTray();
    void applySettings();

    PillRepository& repo_;
    FileStorage& storage_;
    HWND hwnd_ = nullptr;
    int page_ = kToday;
    bool saveFailed_ = false;
    TrayIcon tray_;
    bool trayHintShown_ = false;
    bool reminderOpen_ = false;
    std::map<std::wstring, ReminderState> reminded_;
    Date purchaseNoticeDay_;
    long long lastSavedMinute_ = 0;
    std::wstring banner_;

    // Шапка
    HWND tabs_[4] = {};
    HWND profileLabel_ = nullptr, profile_ = nullptr;
    // «Сегодня»
    HWND bannerClose_ = nullptr, todayTitle_ = nullptr, todayList_ = nullptr, takeBtn_ = nullptr,
         skipBtn_ = nullptr, intakeBtn_ = nullptr, todayHint_ = nullptr;
    // «Препараты»
    HWND search_ = nullptr, filter_ = nullptr, addBtn_ = nullptr, medList_ = nullptr, editBtn_ = nullptr,
         pauseBtn_ = nullptr, finishBtn_ = nullptr, refillBtn_ = nullptr, medFooter_ = nullptr;
    // «Настройки»
    HWND setTitle_ = nullptr, autostart_ = nullptr, largeFont_ = nullptr, autoSkipLabel_ = nullptr,
         autoSkip_ = nullptr, profilesBtn_ = nullptr, setInfo_ = nullptr;
    // Раздел следующей итерации
    HWND placeholder_ = nullptr;

    std::vector<Dose> doses_;
    std::vector<int> courseRows_;
    RECT cards_[4] = {};
    RECT bannerRect_ = {};
    static const int kCards = 4;
};
