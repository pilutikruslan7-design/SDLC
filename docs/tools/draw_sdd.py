# -*- coding: utf-8 -*-
"""Диаграммы описания дизайна PillTrack: sdd/diagrams/context.png, modules.png, data-model.png.

Запуск: python docs/tools/draw_sdd.py sdd/diagrams"""
import sys
from umldraw import Canvas

out = sys.argv[1] if len(sys.argv) > 1 else "."


def context():
    c = Canvas(1400, 760)
    lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, size=13)
    c.rect(500, 250, 380, 200)
    c.lines_center(690, 315, ["«system»", "PillTrack", "настольное приложение"], ["r", "b", "r"])
    c.actor(110, 140, "Пациент")
    c.actor(110, 470, "Опекун")
    c.actor(1290, 470, "Врач")
    c.component(980, 60, 340, 80, "Windows\nобласть уведомлений, реестр")
    c.component(500, 600, 380, 80, "Файловая система\n%LOCALAPPDATA%\\PillTrack")
    c.component(980, 250, 340, 80, "Браузер\nMicrosoft Print to PDF")
    # Пациент и опекун работают с системой
    c.path([(150, 200), (420, 200), (420, 300), (500, 300)], end="open")
    lbl(285, 200, "курсы, отметки, настройки")
    c.path([(150, 530), (420, 530), (420, 400), (500, 400)], end="open")
    lbl(285, 530, "курсы и отметки близких")
    # Система и Windows
    c.path([(880, 280), (930, 280), (930, 100), (980, 100)], end="open")
    lbl(930, 190, "уведомления,\nзначок в трее,\nавтозапуск")
    # Система и файлы
    c.path([(690, 450), (690, 600)], end="open", start="open")
    lbl(690, 525, "CSV-файлы данных,\nрезервные копии")
    # Отчёт
    c.path([(880, 400), (940, 400), (940, 290), (980, 290)], end="open")
    lbl(940, 430, "HTML-отчёт,\nрасписание на неделю")
    c.path([(1150, 330), (1150, 520), (1240, 520)], end="open")
    lbl(1150, 430, "PDF / распечатка")
    c.save(out + "/context.png")



def modules():
    c = Canvas(1500, 900)
    lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, size=13, bg=False)
    c.package(20, 20, 1460, 860, "PillTrack.exe")
    c.package(50, 70, 900, 200, "Представление и контроллер (окна Win32)")
    c.component(80, 150, 230, 80, "MainWindow\nвкладки, таймер")
    c.component(350, 140, 300, 100, "Dialogs\nкурс, пауза, приём,\nнапоминание, профили")
    c.component(690, 150, 230, 80, "Theme\nцвета, ModalDialog")
    c.package(1000, 70, 450, 200, "Платформа")
    c.component(1040, 150, 370, 80, "Platform\nTrayIcon, Autostart")
    c.package(50, 360, 1400, 320, "Логика")
    c.component(80, 430, 300, 80, "PillRepository\nактивная модель")
    c.component(460, 430, 360, 80, "Schedule\nScheduler, DoseRules, StockRules")
    c.component(900, 430, 250, 80, "Models\nсущности, Validator")
    c.component(1200, 430, 220, 80, "DateTime\nдаты, время, ¼")
    c.component(460, 570, 360, 80, "Statistics, Reports\n(итерации И4–И5)")
    c.package(50, 720, 460, 140, "Хранение")
    c.component(80, 780, 380, 60, "FileStorage")
    c.artifact(900, 760, 400, 80, ["profiles.csv, medicines.csv,", "courses.csv, marks.csv, settings.csv"])
    c.path([(310, 190), (350, 190)], dash=True, end="open")
    c.path([(650, 190), (690, 190)], dash=True, end="open")
    c.path([(920, 190), (960, 190), (960, 120), (1225, 120), (1225, 150)], dash=True, end="open")
    c.path([(180, 230), (180, 430)], dash=True, end="open")
    lbl(188, 300, "команды", "lm")
    c.path([(500, 240), (500, 330), (340, 330), (340, 430)], dash=True, end="open")
    c.path([(260, 430), (260, 230)], end="open")
    lbl(268, 300, "onDataChanged()", "lm")
    c.path([(380, 470), (460, 470)], dash=True, end="open")
    c.path([(820, 470), (900, 470)], dash=True, end="open")
    c.path([(1150, 470), (1200, 470)], dash=True, end="open")
    c.path([(640, 570), (640, 510)], dash=True, end="open")
    c.path([(300, 510), (300, 780)], dash=True, end="open")
    lbl(308, 640, "save(), load()", "lm")
    c.path([(460, 810), (900, 810)], dash=True, end="open")
    lbl(680, 800, "чтение / запись UTF-8", "mb")
    c.save(out + "/modules.png")


def data_model():
    c = Canvas(1460, 560, size=14)
    lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, size=13, bg=False)
    c.classbox(40, 60, 260, "Profile", ["id : int", "name : wstring"])
    c.classbox(420, 40, 330, "Medicine",
               ["id : int", "profileId : int", "name : wstring", "form : MedForm", "dosage : wstring",
                "stock : int  (в четвертях)", "buyAheadDays : int"])
    co = c.classbox(880, 20, 540, "Course",
                    ["id : int", "medicineId : int", "scheme : Scheme", "weekdayMask, everyN : int",
                     "times : vector<int>  (минуты)", "amount : int  (в четвертях)", "instruction : Instruction",
                     "start : Date", "durationDays : int  (0 — бессрочно)", "state : CourseState",
                     "pausedUntil, finishedOn : Date", "note : wstring"])
    c.classbox(880, 340, 540, "Mark",
               ["courseId : int", "date : Date", "plannedMinutes : int  (−1 — разовый приём)",
                "status : DoseStatus", "actual, snoozeUntil : DateTime", "amount : int", "automatic : bool"])
    c.classbox(40, 340, 360, "Settings",
               ["autoSkipMinutes : int = 120", "autostart : bool", "largeFont : bool",
                "currentProfile : int", "lastSeen : int64"])
    c.classbox(470, 360, 300, "DoseStatus",
               ["Pending  ожидает", "Snoozed  отложено", "Taken  принято", "Skipped  пропущено"],
               stereo="enumeration")
    c.path([(300, 110), (420, 110)])
    lbl(312, 100, "1", "lb"); lbl(410, 100, "0..*", "rb")
    c.path([(750, 110), (880, 110)])
    lbl(762, 100, "1", "lb"); lbl(870, 100, "1", "rb")
    y0 = co[1] + co[3]
    c.path([(1150, y0), (1150, 340)])
    lbl(1160, y0 + 4, "1", "lt"); lbl(1160, 332, "0..*", "lb")
    c.path([(880, 440), (770, 440)], dash=True, end="open")
    lbl(825, 432, "status", "mb")
    c.save(out + "/data-model.png")


context()
modules()
data_model()
