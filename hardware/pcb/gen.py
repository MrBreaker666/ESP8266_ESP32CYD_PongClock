#!/usr/bin/env python3
"""Pong Clock D1-mini carrier PCB generator: placement, router, pour, DRC, Gerber/drill/preview.
Coordinates: design in mm, y DOWN (pin 1 at top); flipped to y-up on output."""
import heapq, math, os, sys, zipfile
import numpy as np
import shapely
from shapely.geometry import Point, LineString, Polygon, box, MultiPolygon
from shapely.ops import unary_union

W, H = 72.0, 60.0
G = 0.254
CLR = 0.20          # copper-copper clearance
POUR_CLR = 0.30
EDGE = 0.5          # copper to edge
TW = 0.30           # signal width
PW = 0.80           # 5V width
VIA_D, VIA_DR = 0.8, 0.4
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
os.makedirs(OUT, exist_ok=True)

pads = []   # dict(ref,num,x,y,shape,w,h,drill,net)
silk_lines = []   # (geom) shapely in design coords
silk_text = []    # (text,x,y,size)
holes = []        # NPTH (x,y,d)

def pad(ref, num, x, y, net, d=1.7, drill=1.0, shape="circle"):
    pads.append(dict(ref=ref, num=num, x=x, y=y, shape=shape, w=d, h=d, drill=drill, net=net))

# ---------------- placement ----------------
Lx, Rx, Y0 = 10.16, 33.02, 7.62
Lnames = ["RST", "A0", "D0", "D5", "D6", "D7", "D8", "3V3"]
Rnames = ["TX", "RX", "D1", "D2", "D3", "D4", "GND", "5V"]
Lnet = [None, None, "D0", "D5", "D6", "D7", None, "3V3"]
Rnet = [None, None, "SCL", "SDA", "BTN_A", "BTN_B", "GND", "5V"]
for i in range(8):
    pad("J1", i + 1, Lx, Y0 + 2.54 * i, Lnet[i], shape="rect" if i == 0 else "circle")
    pad("J2", i + 1, Rx, Y0 + 2.54 * i, Rnet[i], shape="rect" if i == 0 else "circle")
    silk_text.append((Lnames[i], Lx - 2.0, Y0 + 2.54 * i, 1.3, "right"))
    silk_text.append((Rnames[i], Rx + 2.0, Y0 + 2.54 * i, 1.3, "left"))
silk_lines.append(box(Lx - 1.37, 0.2, Rx + 1.37, 34.4).exterior.buffer(0.08))
silk_text.append(("USB", (Lx + Rx) / 2, 32.2, 1.6, "center"))
silk_text.append(("J1", Lx, 4.9, 1.0, "center"))
silk_text.append(("J2", Rx, 4.9, 1.0, "center"))
silk_text.append(("D1 MINI", (Lx + Rx) / 2, 20.0, 1.6, "center"))

# U2 74AHCT125 DIP-14 horizontal: pins 1..7 bottom row L->R, 14..8 top row L->R
UX, UYT, UYB = 10.16, 38.1, 45.72
u_net = {1: "GND", 2: "D5", 3: "WR", 4: "GND", 5: "D7", 6: "DATA", 7: "GND",
         8: "CS1", 9: "D6", 10: "GND", 11: "CS2", 12: "D0", 13: "GND", 14: "5V"}
for p in range(1, 15):
    if p <= 7:
        x, y = UX + 2.54 * (p - 1), UYB
    else:
        x, y = UX + 2.54 * (14 - p), UYT
    pad("U1", p, x, y, u_net[p], shape="rect" if p == 1 else "circle")
silk_lines.append(box(UX - 1.4, UYT - 1.4, UX + 15.24 + 1.4, UYB + 1.4).exterior.buffer(0.08))
silk_text.append(("74AHCT125", UX + 7.62, 40.6, 1.2, "center"))
silk_text.append(("U1", UX + 7.62, 43.0, 1.2, "center"))
silk_text.append(("1", UX - 2.3, UYB + 1.3, 1.2, "center"))

# C1 100nF near U2 VCC ; C2 bulk
pad("C1", 1, 5.08, 38.1, "5V", d=1.6, drill=0.8)
pad("C1", 2, 5.08, 40.64, "GND", d=1.6, drill=0.8)
silk_text.append(("C1 100n", 5.08, 43.4, 1.0, "center"))
pad("C2", 1, 12.7, 52.07, "5V", d=1.8, drill=1.0, shape="rect")
pad("C2", 2, 15.24, 52.07, "GND", d=1.8, drill=1.0)
silk_lines.append(Point(13.97, 52.07).buffer(3.4).exterior.buffer(0.08))
silk_text.append(("C2 470u", 22.2, 52.07, 1.0, "center"))

# RTC: 1x4 I2C header (recht of haaks te solderen), module via jumperkabels
RTCX, RTCY = 38.1, 38.1
rtc = [("3V3", "3V3"), ("GND", "GND"), ("SDA", "SDA"), ("SCL", "SCL")]
for i, (lab, net) in enumerate(rtc):
    pad("J3", i + 1, RTCX, RTCY + 2.54 * i, net, shape="rect" if i == 0 else "circle")
    silk_text.append((lab, RTCX + 2.0, RTCY + 2.54 * i, 1.2, "left"))
silk_text.append(("J3 RTC I2C", RTCX - 0.8, RTCY - 2.4, 1.0, "left"))

# knoppen: 2-pins headers (signaal boven, GND onder), A boven B, rechtsonder
for ref, y1, lab in (("K1", 43.18, "BUTTON A"), ("K2", 50.8, "BUTTON B")):
    pad(ref, 1, 58.42, y1, "BTN_" + lab[-1], shape="rect")
    pad(ref, 2, 58.42, y1 + 2.54, "GND")
    silk_text.append((ref + " " + lab, 60.8, y1 + 1.27, 1.0, "left"))

# 5V in (USB-C module header) and 5V out for the panels
pad("J9", 1, 62.23, 21.59, "VIN5", d=1.8, drill=1.0, shape="rect")
pad("J9", 2, 62.23, 24.13, "GND", d=1.8, drill=1.0)
silk_text.append(("J9 USB-C 5V!", 62.23, 19.4, 1.0, "center"))
# resettable fuse F1 (5.08 pitch) in series with the 5V input, TVS D1 across the protected rail
pad("F1", 1, 66.04, 21.59, "VIN5", d=1.9, drill=1.1)
pad("F1", 2, 66.04, 26.67, "5V", d=1.9, drill=1.1)
silk_text.append(("F1 PTC 2A", 66.04, 29.2, 0.9, "center"))
pad("D1", 1, 27.94, 54.61, "5V", d=2.0, drill=1.2, shape="rect")
pad("D1", 2, 40.64, 54.61, "GND", d=2.0, drill=1.2)
silk_lines.append(box(30.0, 52.1, 38.6, 57.1).exterior.buffer(0.08))
silk_text.append(("TVS 6V8", 34.3, 54.61, 0.9, "center"))
silk_text.append(("D1", 34.3, 50.6, 1.0, "center"))
pad("J7", 1, 62.23, 8.89, "5V", d=2.6, drill=1.4, shape="rect")
pad("J7", 2, 62.23, 13.97, "GND", d=2.6, drill=1.4)
silk_lines.append(box(57.4, 5.9, 67.8, 17.0).exterior.buffer(0.08))
silk_text.append(("5V", 64.4, 8.89, 1.2, "left"))
silk_text.append(("GND", 64.4, 13.97, 1.2, "left"))
silk_text.append(("5V SUPPLY", 61.5, 3.4, 0.9, "center"))
silk_text.append(("TO PANELS", 61.5, 4.8, 0.9, "center"))
silk_text.append(("J7", 59.0, 8.89, 1.0, "center"))

# IDC 2x8 headers
idc_net = {1: "CS1", 2: "CS2", 3: None, 4: None, 5: "WR", 6: None, 7: "DATA", 8: "GND", 9: None, 10: None,
           11: "GND", 12: "5V", 13: "GND", 14: "5V", 15: "GND", 16: "5V"}
for ref, cx in (("J4", 50.8),):
    for p in range(1, 17):
        col = (p - 1) % 2
        row = (p - 1) // 2
        pad(ref, p, cx + 2.54 * col, Y0 + 2.54 * row, idc_net[p], shape="rect" if p == 1 else "circle")
    silk_lines.append(box(cx - 1.9, Y0 - 2.0, cx + 2.54 + 1.9, Y0 + 17.78 + 2.0).exterior.buffer(0.08))
silk_text.append(("J4 PANELS DATA", 51.0, 3.2, 1.0, "center"))
silk_text.append(("1", 48.6, 5.2, 1.0, "center"))
silk_text.append(("PONG CLOCK D1 MINI v3", 54.0, H - 2.4, 1.4, "center"))

for hx, hy in ((3.5, 3.5), (W - 3.5, 3.5), (3.5, H - 3.5), (W - 3.5, H - 3.5)):
    holes.append((hx, hy, 3.2))

# ---------------- geometry helpers ----------------
def pad_geom(p, grow=0.0):
    if p["shape"] == "rect":
        return box(p["x"] - p["w"] / 2 - grow, p["y"] - p["h"] / 2 - grow, p["x"] + p["w"] / 2 + grow, p["y"] + p["h"] / 2 + grow)
    return Point(p["x"], p["y"]).buffer(p["w"] / 2 + grow, 16)

tracks = []   # dict(net,layer,w,p1,p2)
vias = []     # dict(net,x,y)
nets = sorted({p["net"] for p in pads if p["net"]})
nx_, ny_ = int(W / G) + 1, int(H / G) + 1
XS = np.arange(nx_) * G
YS = np.arange(ny_) * G
GX, GY = np.meshgrid(XS, YS, indexing="ij")

def copper_objs(layer):
    """list of (net, geom) on layer (0=top,1=bottom) excluding pour"""
    out = [(p["net"] or f"NC_{p['ref']}_{p['num']}", pad_geom(p)) for p in pads]
    for t in tracks:
        if t["layer"] == layer:
            out.append((t["net"], LineString([t["p1"], t["p2"]]).buffer(t["w"] / 2, 8, cap_style=1)))
    for v in vias:
        out.append((v["net"], Point(v["x"], v["y"]).buffer(VIA_D / 2, 16)))
    for hx, hy, d in holes:
        out.append(("HOLE", Point(hx, hy).buffer(d / 2 + 0.3)))
    return out

outline_inner = box(EDGE, EDGE, W - EDGE, H - EDGE)

def masks_for(net, w):
    res = {}
    for layer in (0, 1):
        foreign = [g for n, g in copper_objs(layer) if n != net]
        u = unary_union(foreign) if foreign else Point(0, 0).buffer(0)
        tb = unary_union([u.buffer(CLR + w / 2, 8), shapely.box(-50, -50, 150, 0).union(shapely.box(-50, -50, 0, 150)),
                          shapely.box(-50, H, 150, 150), shapely.box(W, -50, 150, 150)]) if False else u.buffer(CLR + w / 2, 8)
        vb = u.buffer(CLR + VIA_D / 2, 8)
        # edge
        inside_t = outline_inner.buffer(-w / 2 + 1e-9)
        inside_v = outline_inner.buffer(-VIA_D / 2 + 1e-9)
        shapely.prepare(tb); shapely.prepare(vb); shapely.prepare(inside_t); shapely.prepare(inside_v)
        bt = shapely.contains_xy(tb, GX, GY) | ~shapely.contains_xy(inside_t, GX, GY)
        bv = shapely.contains_xy(vb, GX, GY) | ~shapely.contains_xy(inside_v, GX, GY)
        res[layer] = (bt, bv)
    return res

def snap(x, y):
    return int(round(x / G)), int(round(y / G))

def route_net(net, width, order_hint=None):
    ps = [p for p in pads if p["net"] == net]
    if len(ps) < 2:
        return True
    m = masks_for(net, width)
    pnodes = []
    for p in ps:
        i, j = snap(p["x"], p["y"])
        pnodes.append((i, j, p))
        for layer in (0, 1):   # own pad nodes are free
            m[layer][0][i, j] = False
    # prim: start from first pad
    tree = {}  # (layer,i,j) -> True
    first = pnodes[0]
    tree[(0, first[0], first[1])] = True
    tree[(1, first[0], first[1])] = True
    remaining = pnodes[1:]
    ok = True
    while remaining:
        targets = {}
        for (i, j, p) in remaining:
            targets[(0, i, j)] = p
            targets[(1, i, j)] = p
        dist = {}
        prev = {}
        pq = []
        for node in tree:
            dist[node] = 0.0
            heapq.heappush(pq, (0.0, node))
        found = None
        while pq:
            d, node = heapq.heappop(pq)
            if d > dist.get(node, 1e18):
                continue
            if node in targets:
                found = node
                break
            l, i, j = node
            bt, bv = m[l]
            for di, dj in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                a, b = i + di, j + dj
                if a < 0 or b < 0 or a >= nx_ or b >= ny_:
                    continue
                if bt[a, b]:
                    continue
                horiz = di != 0
                cost = 1.0 if (horiz == (l == 0)) else 1.6
                nd = d + cost
                nn = (l, a, b)
                if nd < dist.get(nn, 1e18):
                    dist[nn] = nd; prev[nn] = node
                    heapq.heappush(pq, (nd, nn))
            # via
            o = 1 - l
            if not m[0][1][i, j] and not m[1][1][i, j] and not m[o][0][i, j]:
                nd = d + 14.0
                nn = (o, i, j)
                if nd < dist.get(nn, 1e18):
                    dist[nn] = nd; prev[nn] = node
                    heapq.heappush(pq, (nd, nn))
        if not found:
            ok = False
            print(f"  ROUTE FAIL net {net}: cannot reach", [(p['ref'], p['num']) for (_, _, p) in remaining][:3])
            break
        # backtrack
        path = [found]
        while path[-1] in prev:
            path.append(prev[path[-1]])
        path.reverse()
        for node in path:
            tree[node] = True
        # emit segments / vias
        k = 0
        segs = []
        for a, b in zip(path[:-1], path[1:]):
            if a[0] != b[0]:
                vias.append(dict(net=net, x=a[1] * G, y=a[2] * G))
                tree[(0, a[1], a[2])] = True; tree[(1, a[1], a[2])] = True
            else:
                segs.append((a[0], (a[1] * G, a[2] * G), (b[1] * G, b[2] * G)))
        # merge collinear
        merged = []
        for l, p1, p2 in segs:
            if merged and merged[-1][0] == l and merged[-1][2] == p1:
                l0, q1, q2 = merged[-1]
                d1 = (q2[0] - q1[0], q2[1] - q1[1]); d2 = (p2[0] - p1[0], p2[1] - p1[1])
                if abs(d1[0] * d2[1] - d1[1] * d2[0]) < 1e-9 and (d1[0] * d2[0] + d1[1] * d2[1]) > 0:
                    merged[-1] = (l, q1, p2)
                    continue
            merged.append((l, p1, p2))
        for l, p1, p2 in merged:
            tracks.append(dict(net=net, layer=l, w=width, p1=p1, p2=p2))
        # stub from target pad centre to its node on found layer
        tp = targets[found]
        c = (tp["x"], tp["y"]); n = (found[1] * G, found[2] * G)
        if math.dist(c, n) > 1e-6:
            tracks.append(dict(net=net, layer=found[0], w=width, p1=c, p2=n))
        # also stub for start pad if first
        remaining = [(i, j, p) for (i, j, p) in remaining if p is not tp]
        tree[(0, found[1], found[2])] = True; tree[(1, found[1], found[2])] = True
    # stub for first pad (if any track attaches at its node)
    fp = first[2]
    c = (fp["x"], fp["y"]); n = (first[0] * G, first[1] * G)
    if math.dist(c, n) > 1e-6:
        for t in list(tracks):
            if t["net"] == net and (t["p1"] == n or t["p2"] == n):
                tracks.append(dict(net=net, layer=t["layer"], w=width, p1=c, p2=n))
                break
    return ok

# ---------------- routing ----------------
route_order = [("VIN5", PW), ("5V", PW), ("3V3", TW), ("SCL", TW), ("SDA", TW), ("BTN_A", TW), ("BTN_B", TW),
               ("D5", TW), ("D7", TW), ("D6", TW), ("D0", TW),
               ("CS1", TW), ("CS2", TW), ("WR", TW), ("DATA", TW)]
all_ok = True
for net, w in route_order:
    print("routing", net)
    all_ok &= route_net(net, w)

# ---------------- GND pour ----------------
def pour_for(layer):
    foreign = [g for n, g in copper_objs(layer) if n != "GND"]
    u = unary_union(foreign).buffer(POUR_CLR, 8)
    p = outline_inner.difference(u)
    polys = list(p.geoms) if isinstance(p, MultiPolygon) else [p]
    gpads = unary_union([pad_geom(q) for q in pads if q["net"] == "GND"])
    keep = [q for q in polys if not q.is_empty and q.intersects(gpads) and q.area > 1.0]
    return keep

pours = {0: pour_for(0), 1: pour_for(1)}
# stitching vias
cands = []
t_pour = unary_union(pours[0]).buffer(-0.6); b_pour = unary_union(pours[1]).buffer(-0.6)
foreign_all = unary_union([g for l in (0, 1) for n, g in copper_objs(l) if n != "GND"]).buffer(POUR_CLR + 0.3)
allpads = unary_union([pad_geom(q, 0.9) for q in pads])
for xx in np.arange(6.35, W - 2.0, 12.7):
    for yy in np.arange(3.0, H - 2.0, 12.7):
        pt = Point(xx, yy)
        if (yy < 6 or yy > H - 5 or (xx < 9 and 6 < yy < 28) or allpads.contains(Point(xx, yy))): continue
        if t_pour.contains(pt) and b_pour.contains(pt) and not foreign_all.contains(pt):
            vias.append(dict(net="GND", x=round(xx, 3), y=round(yy, 3)))
pours = {0: pour_for(0), 1: pour_for(1)}

# ---------------- DRC / connectivity ----------------
def layer_objects(layer):
    objs = []
    for p in pads:
        objs.append(("pad", p["net"] or f"NC_{p['ref']}_{p['num']}", pad_geom(p), p))
    for t in tracks:
        if t["layer"] == layer:
            objs.append(("trk", t["net"], LineString([t["p1"], t["p2"]]).buffer(t["w"] / 2, 8), t))
    for v in vias:
        objs.append(("via", v["net"], Point(v["x"], v["y"]).buffer(VIA_D / 2, 16), v))
    for q in pours[layer]:
        objs.append(("pour", "GND", q, None))
    return objs

errors = []
for layer in (0, 1):
    objs = layer_objects(layer)
    geoms = [o[2] for o in objs]
    tree_ = shapely.STRtree(geoms)
    for a, o in enumerate(objs):
        for b in tree_.query(o[2].buffer(POUR_CLR + 0.1)):
            if b <= a:
                continue
            o2 = objs[b]
            if o[1] == o2[1]:
                continue
            d = o[2].distance(o2[2])
            lim = POUR_CLR - 0.02 if "pour" in (o[0], o2[0]) else CLR - 0.02
            if d < lim:
                errors.append(f"L{layer} clearance {d:.3f} between {o[0]}:{o[1]} and {o2[0]}:{o2[1]}")
    for o in objs:
        if o[0] != "pour" and not outline_inner.buffer(1e-6).contains(o[2]) and not (o[0] == "pad"):
            errors.append(f"L{layer} copper too close to edge: {o[0]} {o[1]}")
for p in pads:
    if not outline_inner.contains(pad_geom(p)):
        errors.append(f"pad near edge {p['ref']}-{p['num']}")
# drill spacing
drills = [(p["x"], p["y"], p["drill"], f"{p['ref']}-{p['num']}") for p in pads] + \
         [(v["x"], v["y"], VIA_DR, "via") for v in vias] + [(h[0], h[1], h[2], "mount") for h in holes]
for i in range(len(drills)):
    for j in range(i + 1, len(drills)):
        a, b = drills[i], drills[j]
        gap = math.dist(a[:2], b[:2]) - a[2] / 2 - b[2] / 2
        if gap < 0.3:
            errors.append(f"hole gap {gap:.2f} {a[3]} {b[3]}")

# connectivity via union-find
class UF:
    def __init__(s): s.p = {}
    def f(s, x):
        s.p.setdefault(x, x)
        while s.p[x] != x:
            s.p[x] = s.p[s.p[x]]; x = s.p[x]
        return x
    def u(s, a, b): s.p[s.f(a)] = s.f(b)
uf = UF()
ids = {}
for layer in (0, 1):
    objs = layer_objects(layer)
    for k, o in enumerate(objs):
        key = (layer, k)
        uf.f(key)
        if o[0] == "pad":
            uf.u(key, ("pad", o[3]["ref"], o[3]["num"]))
        if o[0] == "via":
            uf.u(key, ("via", round(o[3]["x"], 3), round(o[3]["y"], 3)))
    tr = shapely.STRtree([o[2] for o in objs])
    for a, o in enumerate(objs):
        for b in tr.query(o[2]):
            if b > a and o[2].intersects(objs[b][2]):
                uf.u((layer, a), (layer, b))
comp = {}
for layer in (0, 1):
    for k, o in enumerate(layer_objects(layer)):
        comp.setdefault(uf.f((layer, k)), set()).add(o[1])
for c, ns in comp.items():
    real = {n for n in ns if not n.startswith("NC_")}
    if len(real) > 1:
        errors.append(f"SHORT between nets {real}")
net_comps = {}
for c, ns in comp.items():
    for n in ns:
        if not n.startswith("NC_"):
            net_comps.setdefault(n, set()).add(c)
for n, cs in net_comps.items():
    if len(cs) > 1:
        errors.append(f"OPEN net {n}: {len(cs)} separate pieces")
for n in nets:
    if n not in net_comps:
        errors.append(f"net {n} missing")

print("ROUTE OK" if all_ok else "ROUTE INCOMPLETE")
print("DRC/connectivity errors:", len(errors))
for e in errors[:40]:
    print("  ", e)
print(f"tracks={len(tracks)} vias={len(vias)} pads={len(pads)}")
if not all_ok or errors:
    sys.exit(1)

# ---------------- output ----------------
def fy(y): return H - y

# silkscreen geometry (y-up output coords)
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
from shapely import affinity
FP = FontProperties(family="DejaVu Sans", weight="bold")
def text_geom(s, x, y, size, align):
    tp = TextPath((0, 0), s, size=size, prop=FP)
    g = Polygon()
    for ring in tp.to_polygons(closed_only=True):
        if len(ring) >= 3:
            g = g.symmetric_difference(Polygon(ring).buffer(0))
    if g.is_empty:
        return g
    minx, miny, maxx, maxy = g.bounds
    w_ = maxx - minx
    cyoff = size * 0.36   # approx half cap height
    if align == "center": dx = x - (minx + w_ / 2)
    elif align == "right": dx = x - maxx
    else: dx = x - minx
    return affinity.translate(g, dx, fy(y) - cyoff)

silk = []
for g in silk_lines:
    silk.append(shapely.transform(g, lambda c: np.column_stack([c[:, 0], H - c[:, 1]])))
for (s, x, y, size, al) in silk_text:
    silk.append(text_geom(s, x, y, size, al))
silk_u = unary_union(silk)
keepout = unary_union([pad_geom(p, 0.25) for p in pads] + [Point(v["x"], v["y"]).buffer(0.6) for v in vias] +
                      [Point(h[0], h[1]).buffer(h[2] / 2 + 0.5) for h in holes])
keepout = shapely.transform(keepout, lambda c: np.column_stack([c[:, 0], H - c[:, 1]]))
silk_u = silk_u.difference(keepout).intersection(box(0.4, 0.4, W - 0.4, H - 0.4))

class GW:
    def __init__(self, name, comment):
        self.l = ["G04 " + comment + "*", "%FSLAX46Y46*%", "%MOMM*%", "G01*", "%LPD*%"]
        self.ap = {}
    def aperture(self, kind, *dims):
        key = (kind,) + dims
        if key not in self.ap:
            self.ap[key] = 10 + len(self.ap)
            code = self.ap[key]
            if kind == "C": self.l.insert(3 + len(self.ap) - 1, f"%ADD{code}C,{dims[0]:.4f}*%")
            elif kind == "R": self.l.insert(3 + len(self.ap) - 1, f"%ADD{code}R,{dims[0]:.4f}X{dims[1]:.4f}*%")
        return self.ap[key]
    @staticmethod
    def c(v): return int(round(v * 1e6))
    def flash(self, kind, x, y, *dims):
        a = self.aperture(kind, *dims)
        self.l.append(f"D{a}*"); self.l.append(f"X{self.c(x)}Y{self.c(y)}D03*")
    def line(self, x1, y1, x2, y2, w):
        a = self.aperture("C", w)
        self.l.append(f"D{a}*"); self.l.append(f"X{self.c(x1)}Y{self.c(y1)}D02*"); self.l.append(f"X{self.c(x2)}Y{self.c(y2)}D01*")
    def ring(self, coords):
        pts = list(coords)
        self.l.append("G36*")
        self.l.append(f"X{self.c(pts[0][0])}Y{self.c(pts[0][1])}D02*")
        for x, y in pts[1:]:
            self.l.append(f"X{self.c(x)}Y{self.c(y)}D01*")
        self.l.append("G37*")
    def poly(self, g, dark=True):
        if g.is_empty: return
        geoms = list(g.geoms) if hasattr(g, "geoms") else [g]
        for q in sorted(geoms, key=lambda z: -z.area):
            if q.geom_type != "Polygon": continue
            self.l.append("%LPD*%"); self.ring(q.exterior.coords)
            if q.interiors:
                self.l.append("%LPC*%")
                for r in q.interiors: self.ring(r.coords)
                self.l.append("%LPD*%")
    def save(self, fn):
        self.l.append("M02*")
        open(os.path.join(OUT, fn), "w").write("\n".join(self.l) + "\n")

def flipg(g):
    return shapely.transform(g, lambda c: np.column_stack([c[:, 0], H - c[:, 1]]))

def copper_file(layer, fn):
    g = GW(fn, f"Pong clock carrier copper layer {layer}")
    for q in sorted(pours[layer], key=lambda z: -z.area):
        g.poly(flipg(q))
    g.l.append("%LPD*%")
    for p in pads:
        if p["shape"] == "rect": g.flash("R", p["x"], fy(p["y"]), p["w"], p["h"])
        else: g.flash("C", p["x"], fy(p["y"]), p["w"])
    for v in vias: g.flash("C", v["x"], fy(v["y"]), VIA_D)
    for t in tracks:
        if t["layer"] == layer:
            g.line(t["p1"][0], fy(t["p1"][1]), t["p2"][0], fy(t["p2"][1]), t["w"])
    g.save(fn)

def mask_file(fn):
    g = GW(fn, "soldermask openings")
    for p in pads:
        if p["shape"] == "rect": g.flash("R", p["x"], fy(p["y"]), p["w"] + 0.1, p["h"] + 0.1)
        else: g.flash("C", p["x"], fy(p["y"]), p["w"] + 0.1)
    g.save(fn)

NAME = "pongclock_d1mini"
copper_file(0, f"{NAME}-F_Cu.GTL")
copper_file(1, f"{NAME}-B_Cu.GBL")
mask_file(f"{NAME}-F_Mask.GTS")
mask_file(f"{NAME}-B_Mask.GBS")
gs = GW("silk", "top silkscreen"); gs.poly(silk_u); gs.save(f"{NAME}-F_Silkscreen.GTO")
go = GW("edge", "board outline")
for (x1, y1, x2, y2) in ((0, 0, W, 0), (W, 0, W, H), (W, H, 0, H), (0, H, 0, 0)):
    go.line(x1, y1, x2, y2, 0.1)
go.save(f"{NAME}-Edge_Cuts.GKO")

def drill_file(fn, items, plated):
    sizes = sorted({round(d, 3) for _, _, d in items})
    L = ["M48", "; Pong clock carrier drill file", "METRIC,TZ", "FMAT,2" if False else "ICI,OFF"]
    L = ["M48", "METRIC,TZ"]
    for i, d in enumerate(sizes, 1): L.append(f"T{i}C{d:.3f}")
    L += ["%", "G90", "G05"]
    for i, d in enumerate(sizes, 1):
        L.append(f"T{i}")
        for x, y, dd in items:
            if round(dd, 3) == d: L.append(f"X{x:.3f}Y{fy(y):.3f}")
    L.append("M30")
    open(os.path.join(OUT, fn), "w").write("\n".join(L) + "\n")
pth = [(p["x"], p["y"], p["drill"]) for p in pads] + [(v["x"], v["y"], VIA_DR) for v in vias]
drill_file(f"{NAME}-PTH.DRL", pth, True)
drill_file(f"{NAME}-NPTH.DRL", [(h[0], h[1], h[2]) for h in holes], False)

# preview PNG
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon as MPoly
def draw(ax, layer, col, title):
    ax.set_facecolor("#0b3d1e")
    ax.add_patch(plt.Rectangle((0, 0), W, H, fc="#0f5a2b", ec="yellow", lw=1))
    for q in pours[layer]:
        qq = flipg(q)
        ax.add_patch(MPoly(np.array(qq.exterior.coords), fc=col, alpha=0.35, ec="none"))
        for r in qq.interiors:
            ax.add_patch(MPoly(np.array(r.coords), fc="#0f5a2b", ec="none"))
    for t in tracks:
        if t["layer"] == layer:
            ax.plot([t["p1"][0], t["p2"][0]], [fy(t["p1"][1]), fy(t["p2"][1])], color=col, lw=t["w"] * 3.6, solid_capstyle="round")
    for p in pads:
        ax.add_patch(plt.Circle((p["x"], fy(p["y"])), p["w"] / 2, fc=col, ec="none") if p["shape"] == "circle" else
                     plt.Rectangle((p["x"] - p["w"] / 2, fy(p["y"]) - p["h"] / 2), p["w"], p["h"], fc=col, ec="none"))
        ax.add_patch(plt.Circle((p["x"], fy(p["y"])), p["drill"] / 2, fc="black", ec="none"))
    for v in vias:
        ax.add_patch(plt.Circle((v["x"], fy(v["y"])), VIA_D / 2, fc="#ddd", ec="none"))
        ax.add_patch(plt.Circle((v["x"], fy(v["y"])), VIA_DR / 2, fc="black", ec="none"))
    for hx, hy, d in holes:
        ax.add_patch(plt.Circle((hx, fy(hy)), d / 2, fc="black", ec="none"))
    if layer == 0:
        geoms = list(silk_u.geoms) if hasattr(silk_u, "geoms") else [silk_u]
        for q in geoms:
            if q.geom_type == "Polygon":
                from matplotlib.path import Path as MP
                from matplotlib.patches import PathPatch
                vs=[];cs=[]
                for ring in [q.exterior]+list(q.interiors):
                    c=np.array(ring.coords); vs+=list(c); cs+=[MP.MOVETO]+[MP.LINETO]*(len(c)-2)+[MP.CLOSEPOLY]
                ax.add_patch(PathPatch(MP(vs,cs), fc="white", ec="none"))
    ax.set_xlim(-1, W + 1); ax.set_ylim(-1, H + 1); ax.set_aspect("equal"); ax.set_title(title)
fig, axs = plt.subplots(1, 2, figsize=(18, 7.4), dpi=110)
draw(axs[0], 0, "#d8453a", "Bovenkant (top: koper rood, silk wit)")
draw(axs[1], 1, "#3a7bd8", "Onderkant (bottom, gezien van boven)")
plt.tight_layout(); plt.savefig(os.path.join(OUT, "preview.png"))

# zip for JLCPCB
zp = os.path.join(os.path.dirname(OUT), "pongclock_d1mini_gerbers.zip")
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
    for fn in sorted(os.listdir(OUT)):
        if fn.endswith((".GTL", ".GBL", ".GTS", ".GBS", ".GTO", ".GKO", ".DRL")):
            z.write(os.path.join(OUT, fn), fn)
print("OK ->", zp)
