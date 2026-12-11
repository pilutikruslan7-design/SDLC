# -*- coding: utf-8 -*-
"""Диаграммы классов PillTrack: sdd/diagrams/class-model.png (логика) и class-ui.png (окна).

Запуск: python draw_class.py <каталог>"""
import sys
from umldraw import Canvas

out = sys.argv[1] if len(sys.argv) > 1 else "."
cx = lambda b, f=0.5: b[0] + b[2] * f
bot = lambda b: b[1] + b[3]
rgt = lambda b: b[0] + b[2]


def model():
    c = Canvas(1440, 790, size=14)
    L = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, bg=False, size=12)
    LI = c.classbox(40, 30, None, "IPillListener", [], ["~+ onDataChanged() : void"], stereo="interface",
                    abstract=True)
    FS = c.classbox(40, 165, None, "FileStorage", ["- dir_ : wstring"],
                    ["+ load(repo : PillRepository&) : bool", "+ save(repo : const PillRepository&) : bool",
                     "+ defaultDir() : wstring", "+ fillDemo(repo, today : Date) : void"],
                    static_ops=("+ defaultDir() : wstring", "+ fillDemo(repo, today : Date) : void"))
    ST = c.classbox(40, 345, 300, "Settings", ["+ autoSkipMinutes : int = 120", "+ autostart : bool",
                    "+ largeFont : bool", "+ currentProfile : int", "+ lastSeen : long long"], [], stereo="struct")
    RX = 450
    RP = c.classbox(RX, 30, None, "PillRepository",
                    ["- profiles_ : vector<Profile>", "- medicines_ : vector<Medicine>",
                     "- courses_ : vector<Course>", "- marks_ : vector<Mark>", "- settings_ : Settings",
                     "- listeners_ : vector<IPillListener*>"],
                    ["+ addListener(l : IPillListener*) : void", "+ addProfile(name : wstring) : int",
                     "+ addCourse(m : Medicine, c : Course) : int",
                     "+ pauseCourse(id : int, until : Date, open : bool) : bool",
                     "+ todayDoses(day : Date) : vector<Dose>", "+ markTaken(id, day, t, now) : bool",
                     "+ markSkipped(id, day, t, now, auto) : bool", "+ snooze(id, day, t, min, now) : bool",
                     "+ applyAutoSkip(now : DateTime) : int", "+ dueDoses(now : DateTime) : vector<Dose>",
                     "+ refill(medicineId : int, quarters : int) : bool", "- notify() : void"])
    UX = rgt(RP) + 90
    SC = c.classbox(UX, 30, None, "Scheduler", [],
                    ["+ isActiveOn(c : Course, day : Date) : bool", "+ timesOn(c : Course, day : Date) : vector<int>",
                     "+ lastDay(c : Course) : Date"], stereo="utility")
    DR = c.classbox(UX, bot(SC) + 25, None, "DoseRules", [],
                    ["+ canTake(s : DoseStatus) : bool", "+ canSnooze(s : DoseStatus) : bool",
                     "+ canCorrect(d : Dose, now : DateTime) : bool",
                     "+ isOverdue(d : Dose, now : DateTime, min : int) : bool"], stereo="utility")
    SR = c.classbox(UX, bot(DR) + 25, None, "StockRules", [],
                    ["+ consumptionOn(cs, day : Date) : int", "+ forecast(stock, cs, today, found&) : Date",
                     "+ needsPurchase(stock, days, cs, today) : bool"], stereo="utility")
    Y2 = 575
    PR = c.classbox(40, Y2, 200, "Profile", ["+ id : int", "+ name : wstring"], [])
    MD = c.classbox(320, Y2, 290, "Medicine", ["+ id : int", "+ profileId : int", "+ name : wstring",
                    "+ form : MedForm", "+ stock : int", "+ buyAheadDays : int"], [])
    CO = c.classbox(690, Y2, 300, "Course", ["+ id : int", "+ medicineId : int", "+ scheme : Scheme",
                    "+ times : vector<int>", "+ amount : int", "+ state : CourseState"], [])
    MK = c.classbox(1070, Y2, 320, "Mark", ["+ courseId : int", "+ date : Date", "+ plannedMinutes : int",
                    "+ status : DoseStatus", "+ actual : DateTime", "+ automatic : bool"], [])
    # ассоциация с наблюдателями
    y = 70
    c.path([(RX, y), (rgt(LI), y)], end="open")
    L(RX - 8, y - 4, "0..*", "rb"); L(rgt(LI) + 50, y - 4, "listeners_", "mb")
    # FileStorage использует репозиторий
    y = 230
    c.path([(rgt(FS), y), (RX, y)], dash=True, end="open")
    L((rgt(FS) + RX) / 2, y - 4, "«use»", "mb")
    # композиция Settings
    y = 420
    c.path([(rgt(ST), y), (RX + 40, y), (RX + 40, bot(RP))], start=None, end="fdia")
    L(rgt(ST) + 8, y - 4, "1", "lb")
    # зависимости от утилит
    for b in (SC, DR, SR):
        yy = b[1] + b[3] / 2
        c.path([(rgt(RP), yy), (UX, yy)], dash=True, end="open")
    L((rgt(RP) + UX) / 2, SC[1] + SC[3] / 2 - 4, "«use»", "mb")
    # композиция сущностей (общая шина)
    xm = cx(RP, 0.6)
    bus = Y2 - 35
    c.path([(xm, bus), (xm, bot(RP))], end="fdia")
    c.path([(cx(PR), bus), (cx(MK), bus)])
    for b in (PR, MD, CO, MK):
        c.path([(cx(b), bus), (cx(b), Y2)], end="open")
        L(cx(b) + 6, Y2 - 6, "0..*", "lb")
    # связи между сущностями
    y = Y2 + 60
    for a, b, m1, m2 in ((PR, MD, "1", "0..*"), (MD, CO, "1", "1"), (CO, MK, "1", "0..*")):
        c.path([(rgt(a), y), (b[0], y)])
        L(rgt(a) + 6, y - 4, m1, "lb"); L(b[0] - 6, y - 4, m2, "rb")
    c.save(out + "/class-model.png")


def ui():
    c = Canvas(1440, 800, size=14)
    L = lambda x, y, t, a="mm": c.label(x, y, t, anchor=a, bg=False, size=12)
    MD = c.classbox(520, 20, None, "ModalDialog", ["# hwnd_ : HWND"],
                    ["+ run(owner : HWND, title, w : int, h : int) : bool", "~# onCreate() : void",
                     "~# onCommand(id : int, code : int) : void", "# close(accepted : bool) : void"],
                    abstract=True)
    Y = 260
    specs = [("CourseDialog", ["+ show(owner, isNew : bool) : bool", "- validateAndSave() : bool"]),
             ("PauseDialog", ["+ show(owner, title) : bool", "+ until() : Date"]),
             ("IntakeDialog", ["+ show(owner) : bool", "+ amount() : int"]),
             ("ReminderDialog", ["+ show(owner) : Result", "+ snoozeMinutes() : int"]),
             ("ProfilesDialog", ["+ show(owner) : void", "- refresh() : void"]),
             ("RefillDialog", ["+ show(owner) : bool", "+ quarters() : int"])]
    x = 30
    boxes = []
    for name, ops in specs:
        w = c.class_size(name, [], ops)[0]
        boxes.append(c.classbox(x, Y, w, name, [], ops))
        x += w + 18
    # обобщение
    bus = Y - 40
    c.path([(cx(MD), bus), (cx(MD), bot(MD))], end="tri")
    c.path([(cx(boxes[0]), bus), (cx(boxes[-1]), bus)])
    for b in boxes:
        c.path([(cx(b), bus), (cx(b), Y)])
    Y3 = 500
    LI = c.classbox(30, Y3, None, "IPillListener", [], ["~+ onDataChanged() : void"], stereo="interface",
                    abstract=True)
    MW = c.classbox(400, Y3, None, "MainWindow",
                    ["- repo_ : PillRepository&", "- storage_ : FileStorage&", "- tray_ : TrayIcon",
                     "- doses_ : vector<Dose>", "- page_ : int"],
                    ["+ create(inst, show : int, inTray : bool) : bool", "+ onDataChanged() : void",
                     "+ showMissedOnStart(lastSeen : DateTime) : void", "- onTimer() : void",
                     "- checkReminders(t : DateTime) : void", "- hideToTray() : void"])
    TI = c.classbox(940, Y3, None, "TrayIcon", ["- data_ : NOTIFYICONDATAW"],
                    ["+ add(owner : HWND, icon, tip) : bool", "+ balloon(title, text) : void",
                     "+ showMenu() : void"])
    AS = c.classbox(940, bot(TI) + 30, None, "Autostart", [],
                    ["+ isEnabled() : bool", "+ setEnabled(on : bool) : bool"], stereo="utility")
    RP = c.classbox(1230, Y3, 150, "PillRepository", [], [])
    FS = c.classbox(1230, Y3 + 110, 150, "FileStorage", [], [])
    # реализация интерфейса
    y = Y3 + 50
    c.path([(MW[0], y), (rgt(LI), y)], dash=True, end="tri")
    # композиция TrayIcon
    y = Y3 + 40
    c.path([(TI[0], y), (rgt(MW), y)], end="fdia")
    L(TI[0] - 6, y - 4, "1", "rb")
    # Autostart
    y = AS[1] + AS[3] / 2
    c.path([(rgt(MW), y), (AS[0], y)], dash=True, end="open")
    L((rgt(MW) + AS[0]) / 2, y - 4, "«use»", "mb")
    # ассоциации с моделью и хранилищем: обход справа над TrayIcon
    top = Y3 - 25
    c.path([(cx(MW, 0.85), Y3), (cx(MW, 0.85), top), (cx(RP), top), (cx(RP), Y3)], end="open")
    L(cx(RP) - 8, Y3 - 6, "1", "rb")
    yb = bot(AS) + 25
    c.path([(cx(MW, 0.85), bot(MW)), (cx(MW, 0.85), yb), (rgt(FS) + 25, yb), (rgt(FS) + 25, FS[1] + FS[3] / 2),
            (rgt(FS), FS[1] + FS[3] / 2)], end="open")
    # MainWindow создаёт диалоги
    yd = Y3 - 55
    c.path([(cx(MW, 0.3), Y3), (cx(MW, 0.3), yd)], dash=True)
    c.path([(cx(boxes[0]), yd), (cx(boxes[-1]), yd)], dash=True)
    for b in boxes:
        c.path([(cx(b), yd), (cx(b), bot(b))], dash=True, end="open")
    L(cx(MW, 0.3) + 8, yd + 14, "«create»", "lm")
    c.save(out + "/class-ui.png")


model()
ui()
