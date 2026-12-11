# -*- coding: utf-8 -*-
"""umldraw — минимальная библиотека отрисовки UML-диаграмм с ручной раскладкой.

Все линии строятся только из горизонтальных и вертикальных отрезков
(ортогональная трассировка по заданным точкам), подписи выводятся на белой
подложке и не пересекаются линиями. Результат — PNG (Pillow).
"""
from PIL import Image, ImageDraw, ImageFont

FONT = "C:/Windows/Fonts/arial.ttf"
FONT_B = "C:/Windows/Fonts/arialbd.ttf"
FONT_I = "C:/Windows/Fonts/ariali.ttf"


class Canvas:
    def __init__(self, w, h, scale=2, size=15):
        self.s = scale
        self.img = Image.new("RGB", (int(w * scale), int(h * scale)), "white")
        self.d = ImageDraw.Draw(self.img)
        self.size = size
        self._fonts = {}

    # ----- служебное -----
    def f(self, kind="r", size=None):
        size = size or self.size
        key = (kind, size)
        if key not in self._fonts:
            path = {"r": FONT, "b": FONT_B, "i": FONT_I}[kind]
            self._fonts[key] = ImageFont.truetype(path, int(size * self.s))
        return self._fonts[key]

    def P(self, x, y):
        return (x * self.s, y * self.s)

    def tw(self, text, kind="r", size=None):
        b = self.d.textbbox((0, 0), text, font=self.f(kind, size))
        return (b[2] - b[0]) / self.s, (b[3] - b[1]) / self.s

    def text(self, x, y, text, kind="r", size=None, anchor="la", fill="black"):
        self.d.text(self.P(x, y), text, font=self.f(kind, size), fill=fill, anchor=anchor)

    def lines_center(self, cx, top, lines, kinds=None, size=None, gap=4):
        """Несколько строк по центру; возвращает нижнюю границу."""
        y = top
        for i, t in enumerate(lines):
            k = kinds[i] if kinds else "r"
            h = (size or self.size) * 1.15
            self.text(cx, y, t, k, size, anchor="ma")
            y += h + gap
        return y

    def save(self, path):
        self.img.save(path)

    # ----- примитивы -----
    def rect(self, x, y, w, h, width=1.4, fill="white", radius=0, dash=False):
        box = [*self.P(x, y), *self.P(x + w, y + h)]
        if radius:
            self.d.rounded_rectangle(box, radius=radius * self.s, outline="black",
                                     width=int(width * self.s), fill=fill)
        else:
            self.d.rectangle(box, outline="black", width=int(width * self.s), fill=fill)

    def hline(self, x1, x2, y, width=1.4):
        self.d.line([self.P(x1, y), self.P(x2, y)], fill="black", width=int(width * self.s))

    def _seg(self, a, b, dash, width):
        if not dash:
            self.d.line([self.P(*a), self.P(*b)], fill="black", width=int(width * self.s))
            return
        (x1, y1), (x2, y2) = a, b
        length = abs(x2 - x1) + abs(y2 - y1)
        if length == 0:
            return
        dx, dy = (x2 - x1) / length, (y2 - y1) / length
        pos, on, off = 0.0, 7.0, 5.0
        while pos < length:
            e = min(pos + on, length)
            self.d.line([self.P(x1 + dx * pos, y1 + dy * pos), self.P(x1 + dx * e, y1 + dy * e)],
                        fill="black", width=int(width * self.s))
            pos += on + off

    def path(self, pts, dash=False, end=None, start=None, width=1.3):
        """Ломаная из ортогональных отрезков. end/start — вид наконечника:
        'open' (стрелка), 'tri' (пустой треугольник — обобщение/реализация),
        'dia' (пустой ромб — агрегация), 'fdia' (закрашенный ромб — композиция)."""
        for a, b in zip(pts, pts[1:]):
            assert a[0] == b[0] or a[1] == b[1], ("не ортогональный отрезок", a, b)
        n = len(pts)
        p = list(pts)
        # укоротить линию под закрытые наконечники
        if end in ("tri", "dia", "fdia"):
            p[-1] = self._shorten(p[-2], p[-1], 14 if end == "tri" else 20)
        if start in ("tri", "dia", "fdia"):
            p[0] = self._shorten(p[1], p[0], 14 if start == "tri" else 20)
        for i in range(n - 1):
            self._seg(p[i], p[i + 1], dash, width)
        if end:
            self._head(pts[-2], pts[-1], end)
        if start:
            self._head(pts[1], pts[0], start)

    @staticmethod
    def _shorten(a, b, d):
        (x1, y1), (x2, y2) = a, b
        if x1 == x2:
            return (x2, y2 - d if y2 > y1 else y2 + d)
        return (x2 - d if x2 > x1 else x2 + d, y2)

    def _head(self, a, b, kind):
        (x1, y1), (x2, y2) = a, b
        if x1 == x2:
            ux, uy = 0, (1 if y2 > y1 else -1)
        else:
            ux, uy = (1 if x2 > x1 else -1), 0
        px, py = -uy, ux
        if kind == "open":
            L, W = 12, 5.5
            p1 = (x2 - ux * L + px * W, y2 - uy * L + py * W)
            p2 = (x2 - ux * L - px * W, y2 - uy * L - py * W)
            self.d.line([self.P(*p1), self.P(x2, y2), self.P(*p2)], fill="black",
                        width=int(1.4 * self.s), joint="curve")
        elif kind == "tri":
            L, W = 14, 8
            pts = [(x2, y2), (x2 - ux * L + px * W, y2 - uy * L + py * W),
                   (x2 - ux * L - px * W, y2 - uy * L - py * W)]
            self.d.polygon([self.P(*q) for q in pts], outline="black", fill="white",
                           width=int(1.3 * self.s))
        elif kind in ("dia", "fdia"):
            L, W = 20, 6.5
            pts = [(x2, y2), (x2 - ux * L / 2 + px * W, y2 - uy * L / 2 + py * W),
                   (x2 - ux * L, y2 - uy * L), (x2 - ux * L / 2 - px * W, y2 - uy * L / 2 - py * W)]
            self.d.polygon([self.P(*q) for q in pts], outline="black",
                           fill="black" if kind == "fdia" else "white", width=int(1.3 * self.s))

    def label(self, x, y, text, anchor="mm", size=None, kind="r", bg=True):
        """Подпись на белой подложке (линии под ней не видны)."""
        lines = text.split("\n")
        sz = size or (self.size - 2)
        widths = [self.tw(t, kind, sz)[0] for t in lines]
        lh = sz * 1.2
        w, h = max(widths) + 6, lh * len(lines) + 2
        if anchor[0] == "m":
            x0 = x - w / 2
        elif anchor[0] == "l":
            x0 = x
        else:
            x0 = x - w
        y0 = y - h / 2 if anchor[1] == "m" else (y if anchor[1] == "t" else y - h)
        if bg:
            self.d.rectangle([*self.P(x0, y0), *self.P(x0 + w, y0 + h)], fill="white")
        for i, t in enumerate(lines):
            self.text(x0 + w / 2, y0 + 1 + i * lh, t, kind, sz, anchor="ma")

    # ----- элементы UML -----
    def class_size(self, name, attrs=(), ops=(), stereo=None):
        lh = self.size * 1.25
        ws = [self.tw(name, "b")[0]] + [self.tw(t.lstrip("~"), "r", self.size - 1)[0] for t in (*attrs, *ops)]
        if stereo:
            ws.append(self.tw("«" + stereo + "»", "r", self.size - 1)[0])
        head = (2 if stereo else 1) * lh + 10
        h = head + len(attrs) * lh + 10 + len(ops) * lh + 10
        return max(ws) + 20, h

    def classbox(self, x, y, w, name, attrs=(), ops=(), stereo=None, abstract=False,
                 static_ops=(), min_h=0):
        """Класс из трёх секций. w=None — ширина по содержимому. Возвращает (x, y, w, h)."""
        if w is None:
            w = self.class_size(name, attrs, ops, stereo)[0]
        lh = self.size * 1.25
        head = (2 if stereo else 1) * lh + 10
        a_h = max(len(attrs), 0) * lh + 10
        o_h = max(len(ops), 0) * lh + 10
        h = max(head + a_h + o_h, min_h)
        self.rect(x, y, w, h)
        ty = y + 6
        if stereo:
            self.text(x + w / 2, ty, "«" + stereo + "»", "r", self.size - 1, anchor="ma")
            ty += lh
        self.text(x + w / 2, ty, name, "i" if abstract else "b", anchor="ma")
        self.hline(x, x + w, y + head)
        yy = y + head + 5
        for a in attrs:
            self.text(x + 8, yy, a, "r", self.size - 1)
            yy += lh
        self.hline(x, x + w, y + head + a_h)
        yy = y + head + a_h + 5
        for o in ops:
            k = "i" if o.startswith("~") else "r"
            t = o.lstrip("~")
            self.text(x + 8, yy, t, k, self.size - 1)
            if o in static_ops:
                tw, _ = self.tw(t, k, self.size - 1)
                self.hline(x + 8, x + 8 + tw, yy + self.size * 1.05, 0.8)
            yy += lh
        return (x, y, w, h)

    def usecase(self, cx, cy, w, h, text):
        self.d.ellipse([*self.P(cx - w / 2, cy - h / 2), *self.P(cx + w / 2, cy + h / 2)],
                       outline="black", width=int(1.4 * self.s), fill="white")
        lines = text.split("\n")
        lh = self.size * 1.2
        top = cy - lh * len(lines) / 2
        for i, t in enumerate(lines):
            self.text(cx, top + i * lh, t, anchor="ma")

    def actor(self, cx, top, name):
        s = self.s
        r = 11
        self.d.ellipse([*self.P(cx - r, top), *self.P(cx + r, top + 2 * r)], outline="black",
                       width=int(1.4 * s))
        neck, hip = top + 2 * r, top + 2 * r + 30
        self.d.line([self.P(cx, neck), self.P(cx, hip)], fill="black", width=int(1.4 * s))
        self.d.line([self.P(cx - 20, neck + 10), self.P(cx + 20, neck + 10)], fill="black",
                    width=int(1.4 * s))
        self.d.line([self.P(cx, hip), self.P(cx - 15, hip + 24)], fill="black", width=int(1.4 * s))
        self.d.line([self.P(cx, hip), self.P(cx + 15, hip + 24)], fill="black", width=int(1.4 * s))
        y = hip + 30
        for t in name.split("\n"):
            self.text(cx, y, t, anchor="ma")
            y += self.size * 1.2
        return hip + 24

    def state(self, x, y, w, h, name, body=()):
        self.rect(x, y, w, h, radius=12)
        lh = self.size * 1.2
        self.text(x + w / 2, y + 7, name, "b", anchor="ma")
        if body:
            self.hline(x, x + w, y + 7 + lh + 5)
            yy = y + 7 + lh + 10
            for t in body:
                self.text(x + w / 2, yy, t, "r", self.size - 1, anchor="ma")
                yy += lh

    def initial(self, cx, cy, r=10):
        self.d.ellipse([*self.P(cx - r, cy - r), *self.P(cx + r, cy + r)], fill="black")

    def final(self, cx, cy, r=12):
        self.d.ellipse([*self.P(cx - r, cy - r), *self.P(cx + r, cy + r)], outline="black",
                       width=int(1.4 * self.s), fill="white")
        self.initial(cx, cy, r - 5)

    def component(self, x, y, w, h, name, stereo=None):
        self.rect(x, y, w, h)
        # значок компонента
        ix, iy = x + w - 26, y + 8
        self.rect(ix, iy, 16, 20, width=1)
        self.rect(ix - 5, iy + 4, 10, 4, width=1)
        self.rect(ix - 5, iy + 12, 10, 4, width=1)
        lines = name.split("\n")
        lh = self.size * 1.2
        total = lh * (len(lines) + (1 if stereo else 0))
        yy = y + h / 2 - total / 2
        if stereo:
            self.text(x + w / 2 - 8, yy, "«" + stereo + "»", "r", self.size - 1, anchor="ma")
            yy += lh
        for i, t in enumerate(lines):
            self.text(x + w / 2 - 8, yy, t, "b" if i == 0 else "r", anchor="ma")
            yy += lh

    def package(self, x, y, w, h, name):
        tw, _ = self.tw(name, "b")
        self.rect(x, y, tw + 20, 26)
        self.text(x + 10, y + 5, name, "b")
        self.rect(x, y + 26, w, h - 26, fill=None)

    def node(self, x, y, w, h, lines, d=14):
        """Узел развёртывания (параллелепипед)."""
        s = self.s
        poly_top = [(x, y + d), (x + d, y), (x + w + d, y), (x + w, y + d)]
        poly_side = [(x + w, y + d), (x + w + d, y), (x + w + d, y + h - d), (x + w, y + h)]
        self.d.polygon([self.P(*p) for p in poly_top], outline="black", fill="white", width=int(1.3 * s))
        self.d.polygon([self.P(*p) for p in poly_side], outline="black", fill="white", width=int(1.3 * s))
        self.rect(x, y + d, w, h - d, fill=None)
        yy = y + d + 8
        for i, t in enumerate(lines):
            k = "b" if i == 0 else "r"
            if t.startswith("«"):
                k = "r"
            self.text(x + w / 2, yy, t, k, anchor="ma")
            yy += self.size * 1.2

    def artifact(self, x, y, w, h, lines):
        self.rect(x, y, w, h)
        fx, fy = x + w - 22, y + 6
        self.d.polygon([self.P(fx, fy), self.P(fx + 10, fy), self.P(fx + 15, fy + 5),
                        self.P(fx + 15, fy + 18), self.P(fx, fy + 18)], outline="black",
                       width=int(1 * self.s))
        lh = self.size * 1.2
        yy = y + h / 2 - lh * len(lines) / 2
        for i, t in enumerate(lines):
            self.text(x + w / 2 - 6, yy, t, "r", anchor="ma")
            yy += lh

    def lollipop(self, cx, cy, name, r=9, label_side="below"):
        self.d.ellipse([*self.P(cx - r, cy - r), *self.P(cx + r, cy + r)], outline="black",
                       width=int(1.4 * self.s), fill="white")
        if label_side == "below":
            self.text(cx, cy + r + 4, name, anchor="ma")
        else:
            self.text(cx + r + 6, cy - self.size * 0.6, name)

    def socket(self, cx, cy, r=13, open_to="left"):
        # полуокружность «гнездо» требуемого интерфейса
        start, end = {"left": (270, 90), "right": (90, 270), "up": (0, 180), "down": (180, 360)}[open_to]
        self.d.arc([*self.P(cx - r, cy - r), *self.P(cx + r, cy + r)], start, end, fill="black",
                   width=int(1.4 * self.s))
