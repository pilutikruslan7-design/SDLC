// MainWindow.h — главное окно PillTrack: вкладки «Сегодня», «Препараты», «Статистика», «Настройки».
// Представление и контроллер архитектуры MVC с активной моделью (ADR-0003).
#pragma once

#include "FileStorage.h"
#include "PillRepository.h"

#include <windows.h>

#include <vector>

class MainWindow : public IPillListener {
public:
    MainWindow(PillRepository& repo, FileStorage& storage) : repo_(repo), storage_(storage) {}
    bool create(HINSTANCE inst, int show);
    void onDataChanged() override;

    static DateTime now();

private:
    enum Page { kToday = 0, kMedicines = 1, kStats = 2, kSettings = 3 };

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

    const Dose* selectedDose() const;
    const Course* selectedCourse() const;
    void markSelected(bool taken);
    void addIntake();
    void editCourse(bool isNew);
    void pauseOrResume();
    void finishCourse();

    PillRepository& repo_;
    FileStorage& storage_;
    HWND hwnd_ = nullptr;
    int page_ = kToday;
    bool saveFailed_ = false;

    // Шапка
    HWND tabs_[4] = {};
    HWND profileLabel_ = nullptr, profile_ = nullptr;
    // «Сегодня»
    HWND todayTitle_ = nullptr, todayList_ = nullptr, takeBtn_ = nullptr, skipBtn_ = nullptr,
         intakeBtn_ = nullptr, todayHint_ = nullptr;
    // «Препараты»
    HWND search_ = nullptr, filter_ = nullptr, addBtn_ = nullptr, medList_ = nullptr, editBtn_ = nullptr,
         pauseBtn_ = nullptr, finishBtn_ = nullptr, medFooter_ = nullptr;
    // Разделы следующих итераций
    HWND placeholder_ = nullptr;

    std::vector<Dose> doses_;
    std::vector<int> courseRows_;
    RECT cards_[4] = {};
    int cardCount_ = 3;
};
