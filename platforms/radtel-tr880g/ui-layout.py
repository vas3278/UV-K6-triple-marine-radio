"""Host-only geometry prototype; candidate 240x320, not a firmware renderer."""
import itertools
import json
from pathlib import Path
W,H=240,320
def layout(screen):
    a=[("status",4,4,232,16,29)]
    if screen=="all":
        for i in range(3):
            y=26+92*i
            a += [(f"v{i}.name",4,y,192,16,24),(f"v{i}.freq",4,y+18,192,24,12),
                  (f"v{i}.flags",4,y+44,192,16,24),(f"v{i}.history",4,y+62,192,16,24),
                  (f"v{i}.rssi",204,y,32,78,0)]
    elif screen=="detail":
        a += [("name",4,26,232,16,29),("rx",4,48,232,24,14),("tx",4,76,232,24,14)]
        a += [(n,4,110+i*22,232,16,29) for i,n in enumerate(("mode","code_rx","code_tx","power","sql","rssi","history","state"))]
    elif screen=="menu":
        for i in range(10):
            a += [(f"menu{i}",4,26+i*27,112,16,14),(f"value{i}",124,26+i*27,112,16,14)]
    elif screen=="search":
        a += [(n,4,26+i*27,232,16,29) for i,n in enumerate(("target","mmsi","distance","bearing","relative","closing","gps","age","alarm","watch"))]
    else: raise ValueError(screen)
    a += [("footer",4,302,232,16,29)]
    return a
def errors(screen, items):
    out=[]
    for n,x,y,w,h,chars in items:
        if min(x,y)<0 or min(w,h)<=0 or x+w>W or y+h>H:
            out.append(f"{screen}: {n} outside {W}x{H}: {x,y,w,h}")
        cell=16 if h==24 else 8
        if chars*cell>w: out.append(f"{screen}: {n} text {chars} x {cell}px > {w}px")
    for (n,x,y,w,h,_),(m,X,Y,W2,H2,_) in itertools.combinations(items,2):
        dx=min(x+w,X+W2)-max(x,X);dy=min(y+h,Y+H2)-max(y,Y)
        if dx>0 and dy>0: out.append(f"{screen}: {n} overlaps {m}: {dx}x{dy}px")
    return out
def main():
    screens={s:layout(s) for s in ("all","detail","menu","search")}
    err=[e for s,a in screens.items() for e in errors(s,a)]
    assert errors("negative",[("A",0,0,16,16,2),("B",8,8,16,16,2)])
    report={"resolution":[W,H],"status":"FAIL" if err else "PASS","screens":{s:len(a) for s,a in screens.items()},"errors":err,"scope":"geometry and fixed-cell capacity only; no glyph or hardware validation"}
    print(json.dumps(report,ensure_ascii=False,indent=2))
    return bool(err)
if __name__=="__main__": raise SystemExit(main())
