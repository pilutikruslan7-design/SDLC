// Theme.h — оформление интерфейса PillTrack по макетам SRS (рисунки 3–8) и общие элементы окон.
#pragma once

#include <windows.h>

#include <string>

namespace Theme {

const COLORREF kNavy      = RGB(36, 55, 77);     // Шапка главного окна
const COLORREF kNavyLight = RGB(64, 86, 112);    // Наведение на вкладку
const COLORREF kBlue      = RGB(49, 116, 222);   // Основная кнопка, активная вкладка
const COLORREF kBlueDark  = RGB(32, 92, 186);
const COLORREF kPage      = RGB(246, 248, 251);  // Фон страницы
const COLORREF kCard      = RGB(255, 255, 255);  // Карточки и таблицы
const COLORREF kBorder    = RGB(208, 214, 224);
const COLORREF kText      = RGB(33, 37, 41);
const COLORREF kMuted     = RGB(108, 117, 125);
const COLORREF kGreen     = RGB(30, 140, 70);    // «принято»
const COLORREF kOrange    = RGB(214, 120, 0);    // «отложено», заканчивается запас
const COLORREF kRed       = RGB(196, 50, 50);    // «пропущено»
const COLORREF kBanner    = RGB(252, 242, 226);  // Плашка-уведомление

void init(double scale = 1.0);   // Создаёт кисти и шрифты; scale > 1 — крупный шрифт
void release();
double scale();
int px(int value);               // Размер с учётом масштаба шрифта

HBRUSH pageBrush();
HBRUSH cardBrush();
HBRUSH navyBrush();
HFONT uiFont();
HFONT boldFont();
HFONT titleFont();
HFONT bigFont();                 // Значения в карточках показателей

// Кнопки со стилем BS_OWNERDRAW. Вид задаётся свойством окна (см. button()).
enum class ButtonKind { Primary, Secondary, Tab, TabActive };
void drawButton(const DRAWITEMSTRUCT* dis);
void setButtonKind(HWND button, ButtonKind kind);

// Обработка WM_CTLCOLOR* — цвета подписей и полей ввода.
LRESULT handleCtlColor(UINT msg, WPARAM wParam, LPARAM lParam);

// Карточка показателя: рамка, цветная полоса слева, подпись и значение.
void drawCard(HDC dc, const RECT& r, const std::wstring& caption, const std::wstring& value,
              COLORREF accent);
// Плашка-уведомление с полосой слева.
void drawBanner(HDC dc, const RECT& r, const std::wstring& text);

// Создание элементов управления со шрифтом темы.
HWND label(HWND parent, const wchar_t* text, int x, int y, int w, int h, int id = 0);
HWND edit(HWND parent, int id, int x, int y, int w, int h, DWORD extraStyle = 0);
HWND button(HWND parent, const wchar_t* text, int id, int x, int y, int w, int h,
            ButtonKind kind = ButtonKind::Secondary);
HWND combo(HWND parent, int id, int x, int y, int w, int h);
HWND check(HWND parent, const wchar_t* text, int id, int x, int y, int w, int h);
HWND listView(HWND parent, int id, int x, int y, int w, int h);
void addColumn(HWND list, int index, const wchar_t* title, int width);

std::wstring getText(HWND h);
void setText(HWND h, const std::wstring& s);

}  // namespace Theme

// Базовый класс модального окна (диалога), создаваемого без файла ресурсов.
// Порядок работы задан шаблонным методом run(); наследники реализуют onCreate/onCommand.
class ModalDialog {
public:
    virtual ~ModalDialog() = default;
    // Возвращает true, если пользователь подтвердил ввод.
    bool run(HWND owner, const wchar_t* title, int width, int height);

protected:
    virtual void onCreate() = 0;
    virtual void onCommand(int id, int code) = 0;
    void close(bool accepted);
    void warn(const wchar_t* text) const;

    HWND hwnd_ = nullptr;

private:
    static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
    bool done_ = false;
    bool accepted_ = false;
};
