# -*- coding: utf-8 -*-
"""Диаграмма компонентов (sdd/diagrams/component.png)."""
import sys
from umldraw import Canvas

c = Canvas(1500, 940)
lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, bg=False, size=13)

c.package(20, 20, 1150, 810, "Voenkomat.exe")
c.package(50, 70, 1090, 190, "Представление и контроллер (UI)")
c.package(50, 380, 300, 200, "Хранение данных")
c.package(390, 380, 750, 420, "Модель (Core)")

c.component(90, 150, 240, 70, "MainWindow")
c.component(460, 140, 320, 90, "Dialogs\nPersonDialog, VvkDialog,\nServiceDialog")
c.component(870, 150, 240, 70, "Theme\nцвета хаки, ModalDialog")
c.component(80, 450, 220, 70, "CsvStorage")
c.component(420, 450, 260, 70, "PersonnelRepository")
c.component(760, 450, 300, 90, "Rules\nMedicalBoard,\nServiceAssignment")
c.component(520, 670, 320, 80, "Models\nConscript, Validator")
c.component(1220, 140, 260, 90, "Win32 API\nuser32, gdi32, comctl32", stereo="library")
c.artifact(80, 860, 240, 60, ["personnel.csv"])

# Интерфейс IRepositoryListener: предоставляет MainWindow, требует PersonnelRepository
c.path([(250, 220), (250, 281)])
c.lollipop(250, 290, "", r=9)
c.socket(250, 290, r=16, open_to="up")
c.path([(250, 306), (250, 330), (450, 330), (450, 450)])
lbl(350, 336, "IRepositoryListener", "mt")

# Зависимости
c.path([(310, 220), (310, 300), (560, 300), (560, 450)], dash=True, end="open")
lbl(450, 296, "команды", "mb")
c.path([(130, 220), (130, 450)], dash=True, end="open")
lbl(138, 425, "save()", "lm")
c.path([(330, 185), (460, 185)], dash=True, end="open")
c.path([(780, 185), (870, 185)], dash=True, end="open")
c.path([(1110, 185), (1220, 185)], dash=True, end="open")
c.path([(770, 230), (770, 450)], dash=True, end="open")
c.path([(680, 485), (760, 485)], dash=True, end="open")
c.path([(600, 520), (600, 670)], dash=True, end="open")
c.path([(800, 540), (800, 670)], dash=True, end="open")
c.path([(280, 520), (280, 710), (520, 710)], dash=True, end="open")
c.path([(200, 520), (200, 860)], dash=True, end="open")
lbl(208, 770, "чтение / запись\nUTF-8", "lm")

c.save(sys.argv[1] if len(sys.argv) > 1 else "component.png")
