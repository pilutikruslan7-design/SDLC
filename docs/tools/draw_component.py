# -*- coding: utf-8 -*-
"""Диаграмма компонентов PillTrack (sdd/diagrams/component.png)."""
import sys
from umldraw import Canvas

c = Canvas(1500, 990)
lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, bg=False, size=13)

c.package(20, 20, 1150, 850, "PillTrack.exe")
c.package(50, 70, 1090, 190, "Представление и контроллер (окна Win32)")
c.package(50, 350, 330, 170, "Платформа")
c.package(420, 350, 720, 480, "pillcore (статическая библиотека, без windows.h)")

c.component(90, 150, 230, 70, "MainWindow")
c.component(400, 140, 320, 90, "Dialogs\nкурс, пауза, приём,\nнапоминание, профили")
c.component(800, 150, 300, 70, "Theme\nцвета, ModalDialog")
c.component(80, 420, 270, 80, "Platform\nTrayIcon, Autostart")
c.component(450, 420, 250, 70, "PillRepository")
c.component(780, 415, 330, 90, "Schedule\nScheduler, DoseRules,\nStockRules")
c.component(450, 580, 250, 70, "FileStorage")
c.component(780, 580, 330, 80, "Models\nсущности, Validator")
c.component(780, 715, 330, 70, "DateTime\nдаты, время, ¼")
c.component(1220, 130, 260, 110, "Win32 API\nuser32, gdi32,\ncomctl32, shell32", stereo="library")
c.component(1220, 520, 260, 80, "pill_tests", stereo="executable")
c.artifact(420, 900, 340, 70, ["profiles.csv, medicines.csv, courses.csv,", "marks.csv, settings.csv"])

# Интерфейс IPillListener: предоставляет MainWindow, требует PillRepository
c.path([(200, 220), (200, 281)])
c.lollipop(200, 290, "", r=9)
c.socket(200, 290, r=16, open_to="up")
c.path([(200, 306), (200, 315), (480, 315), (480, 420)])
lbl(340, 319, "IPillListener", "mt")

# Зависимости
c.path([(320, 185), (400, 185)], dash=True, end="open")
c.path([(720, 185), (800, 185)], dash=True, end="open")
c.path([(1100, 185), (1220, 185)], dash=True, end="open")
c.path([(120, 220), (120, 420)], dash=True, end="open")
c.path([(600, 230), (600, 420)], dash=True, end="open")
lbl(608, 300, "команды", "lm")
c.path([(90, 200), (35, 200), (35, 615), (450, 615)], dash=True, end="open")
lbl(260, 611, "save(), load()", "mb")
c.path([(700, 455), (780, 455)], dash=True, end="open")
c.path([(575, 580), (575, 490)], dash=True, end="open")
c.path([(945, 505), (945, 580)], dash=True, end="open")
c.path([(945, 660), (945, 715)], dash=True, end="open")
c.path([(700, 615), (780, 615)], dash=True, end="open")
c.path([(575, 650), (575, 900)], dash=True, end="open")
lbl(583, 760, "чтение / запись\nUTF-8", "lm")
c.path([(1220, 560), (1140, 560)], dash=True, end="open")
lbl(1180, 556, "«use»", "mb")

c.save(sys.argv[1] if len(sys.argv) > 1 else "component.png")
