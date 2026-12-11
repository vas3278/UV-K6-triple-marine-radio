#!/usr/bin/env python3
"""Deterministic V3 manual preview; native shared-core LCD, no RF hardware."""
import argparse
import ctypes as C
import html
import pathlib
import subprocess
import tempfile
import re

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SOURCES = "triple controls plans ptt ptt_input scheduler detector environment window squelch display runtime probe tx_fsm storage telemetry loop".split()

def svg(data):
    assert len(data) == 1024
    pixels = "".join(f'<rect x="{x}" y="{y}" width="1" height="1"/>' for y in range(64) for x in range(128) if data[(y//8)*128+x] & (1<<(y%8)))
    return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 64" shape-rendering="crispEdges"><rect width="128" height="64" fill="#b5c99b"/><g fill="#17251a">'+pixels+'</g></svg>'

def render_text(text):
    # Preserve the source text verbatim, including tables and code examples.
    return '<pre class="source">'+html.escape(text)+'</pre>'

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--output", type=pathlib.Path, default=HERE/"output")
    p.add_argument("--cc", default="cc")
    a=p.parse_args()
    a.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        lib=pathlib.Path(tmp)/"radio.so"
        subprocess.run([a.cc,"-std=c11","-shared","-fPIC","-O2","-I",str(ROOT),str(ROOT/"emulator/bridge.c"),*[str(ROOT/"triple"/(s+".c")) for s in SOURCES],"-lm","-o",str(lib)],check=True)
        r=C.CDLL(str(lib))
        r.sim_frame.restype=C.POINTER(C.c_uint8)
        r.sim_tick.argtypes=[C.c_int,C.c_uint,C.c_int]
        def tick(key=16, ms=100):
            for _ in range(ms): r.sim_tick(key,0,1)
        def press(key,ms=100):
            tick(key,ms);tick()
        frames=[]
        def capture(name,title):
            data=bytes(r.sim_frame()[:1024])
            assert any(data), name
            path=a.output/(name+".svg")
            path.write_text(svg(data),encoding="utf-8")
            frames.append((name,title,data))
        r.sim_init();tick(ms=1000);capture("home","Основной экран")
        press(11);capture("select","Выбор следующей ВРС")
        press(12,750);capture("menu","Главное меню: длительное M")
        press(11);capture("menu-next","Следующий пункт меню")
        assert frames[0][2]!=frames[1][2], "Selection did not change LCD"
        assert frames[1][2]!=frames[2][2], "Menu did not open"
    sha=subprocess.check_output(["git","rev-parse","HEAD"],cwd=ROOT,text=True).strip()
    dirty=bool(subprocess.check_output(["git","status","--porcelain","--untracked-files=no"],cwd=ROOT,text=True).strip())
    intro=(HERE/"chapters/01-introduction.md").read_text(encoding="utf-8")
    manual=(ROOT/"platforms/uvk6-v3/USER-MANUAL-RU.md").read_text(encoding="utf-8")
    figures="".join(f'<figure><img src="{name}.svg" alt="{html.escape(title)}"><figcaption>{html.escape(title)}</figcaption></figure>' for name,title,_ in frames)
    page='<!doctype html><html lang="ru"><meta charset="utf-8"><title>TMRadio V3 1.089</title><style>body{font:16px system-ui;max-width:900px;margin:40px auto;padding:20px}pre.source{white-space:pre-wrap;font:inherit}figure{break-inside:avoid}img{width:384px;max-width:100%;image-rendering:pixelated}@media print{body{margin:0}}</style><h1>TMRadio V3 — 1.089</h1><p>Исходники: '+sha+(' (изменённое рабочее дерево)' if dirty else '')+'</p><p>Предварительное руководство. Кадры общего ядра в программной модели; не аппаратные снимки V3.</p>'+render_text(intro)+figures+render_text(manual)+'</html>'
    (a.output/"index.html").write_text(page,encoding="utf-8")
    print(a.output/"index.html")

if __name__=="__main__":
    main()
