# -*- coding: utf-8 -*-
"""Диаграмма вариантов использования PillTrack (sdd/diagrams/use-case.png)."""
import sys
from umldraw import Canvas

c = Canvas(1500, 900)
lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, bg=False, size=13)
c.rect(200, 20, 1110, 860, width=1.6)
c.text(755, 32, "PillTrack", "b", anchor="ma")

A, B, C = 400, 760, 1110
W, H = 270, 60
left = {"UC-01": (100, "UC-01 Добавить\nпрепарат и курс"),
        "UC-02": (185, "UC-02 Изменить, приостановить\nили завершить курс"),
        "UC-03": (270, "UC-03 Просмотреть\nрасписание на день"),
        "UC-04": (355, "UC-04 Отметить\nприём"),
        "UC-05": (440, "UC-05 Исправить\nотметку"),
        "UC-06": (525, "UC-06 Принять разовую\nдозу по необходимости"),
        "UC-07": (610, "UC-07 Пополнить\nзапас"),
        "UC-11": (695, "UC-11 Настроить\nпрограмму")}
for _, (y, t) in left.items():
    c.usecase(A, y, W, H, t)
c.usecase(A, 820, W, H, "UC-10 Управлять\nпрофилями")
c.usecase(B, 142, W, H, "Проверить\nвведённые данные")
c.usecase(B, 440, W, H, "Списать\nзапас")
c.usecase(B, 700, W, H, "Сохранить\nданные в CSV")
c.usecase(C, 170, W, H, "UC-08 Напомнить\nо приёме")
c.usecase(C, 300, W, H, "Отложить\nнапоминание")
c.usecase(C, 440, W, H, "UC-09 Автоматически\nпропустить дозу")
c.usecase(C, 580, W, H, "Напомнить\nо покупке")

# Пациент — слева, общая шина
bus = 240
c.actor(80, 380, "Пациент")
c.path([(102, 420), (bus, 420)])
c.path([(bus, 100), (bus, 695)])
for y in [100, 185, 270, 355, 440, 525, 610, 695]:
    c.path([(bus, y), (A - W / 2, y)], end="open")
# Опекун наследует Пациента и управляет профилями
c.actor(80, 700, "Опекун")
c.path([(80, 700), (80, 520)], end="tri")
c.path([(102, 820), (A - W / 2, 820)], end="open")
# Таймер — справа
c.actor(1410, 260, "Таймер\nсистемы")
c.path([(1388, 300), (1350, 300)])
c.path([(1350, 170), (1350, 440)])
c.path([(1350, 170), (C + W / 2, 170)], end="open")
c.path([(1350, 440), (C + W / 2, 440)], end="open")

# include
c.path([(A + W / 2, 100), (B, 100), (B, 142 - H / 2)], dash=True, end="open")
lbl(600, 96, "«include»", "mb")
c.path([(A + W / 2, 185), (B, 185), (B, 142 + H / 2)], dash=True, end="open")
lbl(600, 189, "«include»", "mt")
c.path([(A + W / 2, 355), (B - 40, 355), (B - 40, 440 - H / 2 + 2)], dash=True, end="open")
lbl(600, 351, "«include»", "mb")
c.path([(A + W / 2, 525), (B - 40, 525), (B - 40, 440 + H / 2 - 2)], dash=True, end="open")
lbl(600, 529, "«include»", "mt")
c.path([(A + W / 2, 610), (B, 610), (B, 700 - H / 2)], dash=True, end="open")
lbl(600, 606, "«include»", "mb")
c.path([(A + W / 2, 820), (B, 820), (B, 700 + H / 2)], dash=True, end="open")
lbl(600, 816, "«include»", "mb")
c.path([(C - W / 2, 440), (B + W / 2, 440)], dash=True, end="open")
lbl(935, 436, "«include»", "mb")
# extend
c.path([(C, 300 - H / 2), (C, 170 + H / 2)], dash=True, end="open")
lbl(C + 8, 235, "«extend»", "lm")
c.path([(C - W / 2, 580), (B + 40, 580), (B + 40, 440 + H / 2 - 2)], dash=True, end="open")
lbl(890, 584, "«extend»\n[запас ниже порога]", "mt")

c.save(sys.argv[1] if len(sys.argv) > 1 else "use-case.png")
