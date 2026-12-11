# -*- coding: utf-8 -*-
"""Диаграмма активности: напоминание о приёме (sdd/diagrams/activity-reminder.png)."""
import sys
from umldraw import Canvas

c = Canvas(1100, 1200, size=14)
lbl = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, bg=False, size=13)
P, S, T = 175, 550, 925


def act(cx, cy, text, w=250, h=52):
    c.rect(cx - w / 2, cy - h / 2, w, h, radius=14)
    lines = text.split("\n")
    lh = c.size * 1.2
    top = cy - lh * len(lines) / 2
    for i, t in enumerate(lines):
        c.text(cx, top + i * lh, t, anchor="ma")


def dec(cx, cy, r=15):
    pts = [(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)]
    c.d.polygon([c.P(*p) for p in pts], outline="black", fill="white", width=int(1.4 * c.s))


for x in (10, 340, 760, 1090):
    c.path([(x, 10), (x, 1190)], width=1.4)
c.path([(10, 10), (1090, 10)], width=1.4)
c.path([(10, 50), (1090, 50)], width=1.4)
for x, t in ((P, "Пациент"), (S, "Система"), (T, "Таймер системы")):
    c.text(x, 20, t, "b", anchor="ma")

# Узлы
c.initial(T, 80)
act(T, 150, "Сработал таймер\n(раз в 20 с)")
act(S, 230, "Найти дозы, время\nкоторых наступило")
dec(S, 320)
lbl(S + 18, 300, "есть дозы?", "lm")
c.final(T, 400)
act(S, 400, "Сгруппировать дозы\nпо времени приёма")
act(S, 480, "Показать окно\nнапоминания")
dec(P, 580)
act(T, 580, "Ждать 10, 30\nили 60 минут")
act(P, 660, "Нажать «Принято»", w=240, h=44)
act(S, 660, "Отметить «принято»,\nсписать запас")
dec(S, 750)
lbl(S + 18, 730, "запас ниже порога?", "lm")
act(S, 830, "Показать уведомление\nо покупке")
dec(S, 920)
act(S, 1000, "Отметить «пропущено»")
act(S, 1090, "Сохранить данные\nв CSV")
c.final(S, 1160)

# Переходы
c.path([(T, 90), (T, 124)], end="open")
c.path([(T, 176), (T, 230), (S + 125, 230)], end="open")
c.path([(S, 256), (S, 305)], end="open")
c.path([(S + 15, 320), (T, 320), (T, 388)], end="open")
lbl(740, 316, "[нет]", "mb")
c.path([(S, 335), (S, 374)], end="open")
lbl(S + 8, 355, "[да]", "lm")
c.path([(S, 426), (S, 454)], end="open")
c.path([(S, 506), (S, 540), (P, 540), (P, 565)], end="open")
# Выбор пациента
c.path([(P, 595), (P, 638)], end="open")
lbl(P + 8, 616, "[принято]", "lm")
c.path([(P + 15, 580), (T - 125, 580)], end="open")
lbl(300, 576, "[отложить]", "mb")
c.path([(T + 125, 580), (1070, 580), (1070, 150), (T + 125, 150)], end="open")
c.path([(P - 15, 580), (40, 580), (40, 1000), (S - 125, 1000)], end="open")
lbl(48, 800, "[пропустить\nили нет ответа\nза время\nавтопропуска]", "lm")
c.path([(P + 120, 660), (S - 125, 660)], end="open")
c.path([(S, 686), (S, 735)], end="open")
c.path([(S, 765), (S, 804)], end="open")
lbl(S + 8, 784, "[да]", "lm")
c.path([(S - 15, 750), (380, 750), (380, 920), (S - 15, 920)], end="open")
lbl(450, 746, "[нет]", "mb")
c.path([(S, 856), (S, 905)], end="open")
c.path([(S + 15, 920), (720, 920), (720, 1090), (S + 125, 1090)], end="open")
c.path([(S, 1026), (S, 1064)], end="open")
c.path([(S, 1116), (S, 1148)], end="open")

c.save(sys.argv[1] if len(sys.argv) > 1 else "activity-reminder.png")
