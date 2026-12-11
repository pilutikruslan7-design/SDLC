# -*- coding: utf-8 -*-
"""Диаграмма развёртывания PillTrack (sdd/diagrams/deployment.png)."""
import sys
from umldraw import Canvas

c = Canvas(1060, 900)
lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, bg=False, size=13)

c.node(30, 30, 1000, 600, ["Домашний компьютер пациента", "«device» ПК x86-64, не менее 4 ГБ ОЗУ"])
c.node(60, 120, 600, 480, ["Windows 10/11 x64", "«execution environment»"])
c.artifact(90, 220, 250, 70, ["«artifact»", "PillTrack.exe"])
c.artifact(90, 400, 250, 90, ["«artifact»", "%LOCALAPPDATA%\\PillTrack", "*.csv"])
c.component(380, 200, 250, 110, "Win32 API\nuser32, gdi32,\ncomctl32, shell32", stereo="library")
c.artifact(380, 400, 250, 90, ["«artifact»", "Реестр HKCU\\...\\Run", "PillTrack --tray"])
c.path([(215, 290), (215, 400)], dash=True, end="open")
lbl(223, 345, "«read/write»", "lm")
c.path([(340, 255), (380, 255)], dash=True, end="open")
c.path([(320, 290), (320, 340), (505, 340), (505, 400)], dash=True, end="open")
lbl(412, 336, "«read/write»", "mb")

c.node(760, 130, 240, 80, ["Монитор", "«device» не менее 1280×720"])
c.node(760, 300, 240, 80, ["Клавиатура, мышь", "«device»"])
c.node(760, 470, 240, 80, ["Принтер", "«device» или PDF-принтер"])
c.path([(660, 177), (760, 177)])
lbl(710, 173, "HDMI", "mb")
c.path([(660, 347), (760, 347)])
lbl(710, 343, "USB", "mb")
c.path([(660, 517), (760, 517)])
lbl(710, 513, "USB, Wi-Fi", "mb")

c.node(30, 690, 470, 190, ["Компьютер разработчика", "«device»"])
c.artifact(80, 790, 370, 70, ["«artifact»", "MinGW-w64, CMake, pill_tests.exe"])
c.node(560, 690, 470, 190, ["Сервер Git (GitHub)", "«device»"])
c.artifact(610, 790, 370, 70, ["«artifact»", "репозиторий SDLC, релиз PillTrack.exe"])
c.path([(500, 800), (560, 800)])
lbl(530, 796, "HTTPS", "mb")
c.path([(795, 690), (795, 630)], dash=True, end="open")
lbl(803, 660, "загрузка PillTrack.exe (HTTPS)", "lm")

c.save(sys.argv[1] if len(sys.argv) > 1 else "deployment.png")
