"""Pravi SVG grafikone iz perfmon CSV-a (typeperf), bez dodatnih biblioteka.

Upotreba: python grafikoni.py <perfmon.csv> <faze.txt> <izlazni_folder>
"""
import csv
import os
import re
import sys
from datetime import datetime

csv_putanja, faze_putanja, izlaz = sys.argv[1:4]
os.makedirs(izlaz, exist_ok=True)

redovi = list(csv.reader(open(csv_putanja, encoding="utf-8-sig")))
zaglavlje = redovi[0]
podaci = redovi[1:]
vremena = [datetime.strptime(r[0], "%m/%d/%Y %H:%M:%S.%f") for r in podaci]
sekunde = [(t - vremena[0]).total_seconds() for t in vremena]

faze = []
for red in open(faze_putanja, encoding="utf-8"):
    m = re.match(r"\s*([\d.]+) s\s+(.*)", red)
    if m:
        faze.append((float(m.group(1)), m.group(2).strip()))


def kolona(ime):
    j = next(i for i, c in enumerate(zaglavlje) if c.endswith(ime))
    return [float(r[j]) if r[j].strip() else 0.0 for r in podaci]


def grafikon(fajl, naslov, jedinica, serije, sirina=760, visina=300):
    lm, rm, tm, bm = 70, 20, 40, 45
    w, h = sirina - lm - rm, visina - tm - bm
    xmax = max(sekunde) or 1
    ymax = max(max(v) for _, v, _ in serije) * 1.1 or 1
    x = lambda s: lm + s / xmax * w
    y = lambda v: tm + h - v / ymax * h
    d = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" font-family="Segoe UI, Arial" '
         'font-size="12"><rect width="100%%" height="100%%" fill="white"/>' % (sirina, visina),
         '<text x="%d" y="22" font-size="15" font-weight="bold">%s</text>' % (lm, naslov)]
    for k in range(6):
        v = ymax * k / 5
        d.append('<line x1="%d" y1="%.1f" x2="%d" y2="%.1f" stroke="#e5e5e5"/>' % (lm, y(v), lm + w, y(v)))
        d.append('<text x="%d" y="%.1f" text-anchor="end" fill="#555">%s</text>' % (lm - 6, y(v) + 4, format(v, ",.0f").replace(",", ".")))
    for s in range(0, int(xmax) + 1, 10):
        d.append('<text x="%.1f" y="%d" text-anchor="middle" fill="#555">%d</text>' % (x(s), tm + h + 16, s))
    d.append('<text x="%d" y="%d" text-anchor="middle" fill="#555">vreme [s]</text>' % (lm + w / 2, visina - 6))
    d.append('<text x="14" y="%d" fill="#555" transform="rotate(-90 14 %d)" text-anchor="middle">%s</text>'
             % (tm + h / 2, tm + h / 2, jedinica))
    for s, ime in faze:
        if s <= xmax:
            d.append('<line x1="%.1f" y1="%d" x2="%.1f" y2="%d" stroke="#999" stroke-dasharray="4 3"/>' % (x(s), tm, x(s), tm + h))
    for i, (ime, vrednosti, boja) in enumerate(serije):
        tacke = " ".join("%.1f,%.1f" % (x(s), y(v)) for s, v in zip(sekunde, vrednosti))
        d.append('<polyline fill="none" stroke="%s" stroke-width="2" points="%s"/>' % (boja, tacke))
        d.append('<rect x="%d" y="%d" width="12" height="3" fill="%s"/><text x="%d" y="%d">%s</text>'
                 % (lm + w - 230, tm + 8 + i * 16, boja, lm + w - 213, tm + 13 + i * 16, ime))
    d.append('<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#333"/>' % (lm, tm + h, lm + w, tm + h))
    d.append('<line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#333"/></svg>' % (lm, tm, lm, tm + h))
    open(os.path.join(izlaz, fajl), "w", encoding="utf-8").write("\n".join(d))


grafikon("cpu.svg", "CPU servera", "%", [("Server (100% = jedno jezgro)", kolona(r"Process(Server)\% Processor Time"), "#1f6feb"),
                                        ("ceo računar", kolona(r"Processor(_Total)\% Processor Time"), "#d4a72c")])
grafikon("memorija.svg", "Memorija servera", "KB", [("Private Bytes", [v / 1024 for v in kolona(r"Process(Server)\Private Bytes")], "#1f6feb"),
                                                    ("Working Set", [v / 1024 for v in kolona(r"Process(Server)\Working Set")], "#2da44e")])
grafikon("handle_niti.svg", "Handle-ovi i niti servera", "broj", [("Handle Count", kolona(r"Process(Server)\Handle Count"), "#1f6feb"),
                                                                 ("Thread Count", kolona(r"Process(Server)\Thread Count"), "#cf222e")])
grafikon("context_switch.svg", "Context switch-evi (ceo sistem)", "po sekundi", [("Context Switches/sec", kolona(r"System\Context Switches/sec"), "#8250df")])
grafikon("mreza.svg", "Mrežno opterećenje (TCP, uključen loopback)", "segmenata/s", [("TCPv4 Segments/sec", kolona(r"TCPv4\Segments/sec"), "#bf3989")])
print("grafikoni:", izlaz)
