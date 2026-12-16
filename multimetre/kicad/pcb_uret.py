#!/usr/bin/env python3
"""
KOÇ Multimetre v2 — PCB üretici (KiCad 7 pcbnew Python API).

Adımlar:
  1) sema_uret.py'deki parça/net listesinden kartı kurar (aynı veri → şema ile birebir).
  2) Parçaları bölgelere yerleştirir, GND dolgu alanlarını ekler.
  3) Specctra DSN dışa aktarır  →  Freerouting ile otomatik yol çizimi  →  SES'i okur.
  4) Dolgu alanlarını doldurur, DRC raporu yazar.

Çalıştırma:
  python3 pcb_uret.py yerlestir            # sadece yerleşim (yolsuz)
  python3 pcb_uret.py yonlendir FR.jar     # yerleşim + Freerouting + DRC
"""
import os
import re
import subprocess
import sys

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sema_uret  # noqa: E402

KICAD_FP = "/usr/share/kicad/footprints"
PCB_PATH = os.path.join(HERE, "multimetre.kicad_pcb")

# Kart boyutu ve konumu (mm)
OX, OY = 50.0, 50.0
W, H = 125.0, 82.0

mm = pcbnew.FromMM


def V(x, y):
    return pcbnew.VECTOR2I(mm(OX + x), mm(OY + y))


# ---------------------------------------------------------------------------
# Projeye özel kılıf: ESP32 DevKit V1 (30 pin, iki sıra arası 25.4 mm)
# ---------------------------------------------------------------------------
def write_esp32_footprint():
    lib = os.path.join(HERE, "mm.pretty")
    os.makedirs(lib, exist_ok=True)
    pads = []
    for i in range(15):                       # sol sıra: 1 (EN) üstte → 15 (VIN)
        shape = "rect" if i == 0 else "circle"
        pads.append(f'(pad "{i + 1}" thru_hole {shape} (at 0 {i * 2.54:.2f}) (size 1.7 1.7) (drill 1.0) (layers "*.Cu" "*.Mask"))')
    for i in range(15):                       # sağ sıra: 30 (D23) üstte → 16 (3V3)
        pads.append(f'(pad "{30 - i}" thru_hole circle (at 25.4 {i * 2.54:.2f}) (size 1.7 1.7) (drill 1.0) (layers "*.Cu" "*.Mask"))')
    x0, x1, y0, y1 = -1.45, 26.85, -10.0, 41.5
    body = (f'(fp_rect (start {x0} {y0}) (end {x1} {y1}) (stroke (width 0.12) (type solid)) (fill none) (layer "F.SilkS"))'
            f'(fp_rect (start {x0 - 0.25} {y0 - 0.25}) (end {x1 + 0.25} {y1 + 0.25}) (stroke (width 0.05) (type solid)) (fill none) (layer "F.CrtYd"))'
            f'(fp_rect (start {x0} {y0}) (end {x1} {y0 + 7}) (stroke (width 0.1) (type solid)) (fill none) (layer "F.Fab"))'
            f'(fp_text user "ANTEN" (at 12.7 {y0 + 3.5}) (layer "F.SilkS") (effects (font (size 1.2 1.2) (thickness 0.18))))'
            f'(fp_text user "USB" (at 12.7 {y1 - 2}) (layer "F.SilkS") (effects (font (size 1.2 1.2) (thickness 0.18))))'
            f'(fp_text user "EN" (at 2.4 0) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))'
            f'(fp_text user "3V3" (at 22.6 35.56) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))')
    txt = ('(footprint "ESP32_DevKit_V1_30pin" (version 20221018) (generator pcbnew) (layer "F.Cu")\n'
           '  (descr "ESP32 DevKit V1 (DOIT) 30 pin, 2x15 dişi header, sıralar arası 25.4 mm")\n'
           '  (attr through_hole)\n'
           '  (fp_text reference "REF**" (at 12.7 -11.5) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))\n'
           '  (fp_text value "ESP32_DevKit_V1_30pin" (at 12.7 43) (layer "F.Fab") (effects (font (size 1 1) (thickness 0.15))))\n'
           f'  {body}\n  ' + "\n  ".join(pads) + "\n)\n")
    with open(os.path.join(lib, "ESP32_DevKit_V1_30pin.kicad_mod"), "w", encoding="utf-8") as fh:
        fh.write(txt)
    with open(os.path.join(HERE, "fp-lib-table"), "w", encoding="utf-8") as fh:
        fh.write('(fp_lib_table\n  (lib (name "mm")(type "KiCad")(uri "${KIPRJMOD}/mm.pretty")(options "")(descr "KOÇ Multimetre"))\n)\n')
    return lib


def load_fp(fpid, mm_lib):
    lib, name = fpid.split(":")
    path = mm_lib if lib == "mm" else os.path.join(KICAD_FP, lib + ".pretty")
    fp = pcbnew.FootprintLoad(path, name)
    if fp is None:
        raise RuntimeError(f"kılıf bulunamadı: {fpid}")
    fp.SetFPID(pcbnew.LIB_ID(lib, name))
    return fp


# ---------------------------------------------------------------------------
# Yerleşim (kart içi koordinat, mm; açı derece). Bölgeler:
#   sol-üst: giriş katı | orta: analog | sol-alt: akım | sağ: ESP32 + arayüz
# ---------------------------------------------------------------------------
PLACE = {
    # Ölçü girişleri (ön panel soketlerine kablo)
    "J2": (6, 10, 0), "J1": (6, 22, 0), "J3": (6, 62, 0),
    # Giriş katı
    "D1": (14, 16, 90), "R1": (22, 9, 0), "R2": (30, 13, 90), "C1": (34, 13, 90),
    "D2": (38, 7, 0),
    "K1": (14, 34, 0),          # SRD röle (pad1 referans, 14.2 x 12 mm)
    "D4": (12, 47, 0), "Q2": (20, 49, 0), "R12": (26, 49, 0),
    "R3": (36, 28, 0), "R4": (36, 32, 0), "R5": (36, 36, 0), "R6": (36, 40, 0),
    "D3": (44, 24, 0),
    # Analog
    "U2": (48, 12, 0), "C3": (48, 5, 0),
    "U3": (64, 16, 0), "C4": (70, 8, 0), "C5": (63, 8, 0),
    "U4": (52, 36, 0), "R7": (56, 30, 90), "R8": (60, 30, 90), "C6": (64, 30, 90), "C7": (52, 42, 0),
    # Akım
    "F1": (12, 70, 0), "R13": (42, 66, 90), "R14": (48, 62, 0), "R15": (48, 70, 0), "C9": (52, 66, 90),
    "U5": (58, 66, 0), "C8": (58, 72, 0),
    # ESP32 ve arayüz
    "U1": (88, 16, 0),
    "U6": (72, 52, 0),
    "SW1": (80, 64, 0), "SW2": (80, 74, 0),
    "BZ1": (108, 70, 0), "Q1": (99, 62, 0), "R9": (93, 62, 0),
}
HOLES = [(3.5, 3.5), (W - 3.5, 3.5), (3.5, H - 3.5), (W - 3.5, H - 3.5)]

NETCLASSES = {
    # ad: (iz genişliği mm, aralık mm, via çap, via delik)
    "Guc": (0.5, 0.25, 0.8, 0.4, ["GND", "5V", "RLY_COIL", "BUZ_NEG"]),
    "Akim": (1.5, 0.3, 1.0, 0.5, ["A_IN", "A_FUSED"]),
    "Giris": (0.4, 0.5, 0.8, 0.4, ["V_IN", "R_NODE"]),
}


def build_board():
    mm_lib = write_esp32_footprint()
    board = pcbnew.NewBoard(PCB_PATH)
    ds = board.GetDesignSettings()
    ds.SetCopperLayerCount(2)

    # Net sınıfları
    ns = ds.m_NetSettings
    dflt = ns.m_DefaultNetClass
    dflt.SetTrackWidth(mm(0.25)); dflt.SetClearance(mm(0.2))
    dflt.SetViaDiameter(mm(0.7)); dflt.SetViaDrill(mm(0.35))
    class_of = {}
    for name, (tw, cl, vd, vdr, members) in NETCLASSES.items():
        nc = pcbnew.NETCLASS(name)
        nc.SetTrackWidth(mm(tw)); nc.SetClearance(mm(cl))
        nc.SetViaDiameter(mm(vd)); nc.SetViaDrill(mm(vdr))
        ns.m_NetClasses[name] = nc
        for n in members:
            class_of[n] = nc

    nets = {}

    def net(name):
        if name not in nets:
            ni = pcbnew.NETINFO_ITEM(board, name)
            board.Add(ni)
            if name in class_of:
                ni.SetNetClass(class_of[name])
            nets[name] = ni
        return nets[name]

    for p in sema_uret.P:
        fp = load_fp(p["fp"], mm_lib)
        fp.SetReference(p["ref"])
        fp.SetValue(p["val"])
        x, y, a = PLACE[p["ref"]]
        fp.SetPosition(V(x, y))
        fp.SetOrientationDegrees(a)
        board.Add(fp)
        for pad in fp.Pads():
            if pad.GetNumber() == "":       # mekanik delik
                continue
            n = p["nets"].get(pad.GetNumber())
            if n is None:
                raise RuntimeError(f'{p["ref"]} pad {pad.GetNumber()} için net yok')
            if not n.startswith("NC_"):
                pad.SetNet(net(n))
    for i, (x, y) in enumerate(HOLES):
        h = load_fp("MountingHole:MountingHole_3.2mm_M3", mm_lib)
        h.SetReference(f"H{i + 1}")
        h.SetPosition(V(x, y))
        board.Add(h)
        kz = pcbnew.ZONE(board)                      # vida başı çevresinde bakır yok
        kz.SetIsRuleArea(True)
        kz.SetDoNotAllowCopperPour(True); kz.SetDoNotAllowTracks(True); kz.SetDoNotAllowVias(True)
        kz.SetDoNotAllowPads(False); kz.SetDoNotAllowFootprints(False)
        cu2 = pcbnew.LSET(); cu2.AddLayer(pcbnew.F_Cu); cu2.AddLayer(pcbnew.B_Cu)
        kz.SetLayerSet(cu2)
        o = kz.Outline(); o.NewOutline()
        import math
        for k in range(24):
            ang = 2 * math.pi * k / 24
            o.Append(mm(OX + x + 3.6 * math.cos(ang)), mm(OY + y + 3.6 * math.sin(ang)))
        board.Add(kz)

    # Küçük SMD GND pinleri: dolguya tam bağlantı (termal köprü sığmıyor)
    for fp in board.GetFootprints():
        if fp.GetAttributes() & pcbnew.FP_SMD:
            fp.SetZoneConnection(pcbnew.ZONE_CONNECTION_FULL)

    # Kart kenarı (köşeleri yuvarlatılmamış dikdörtgen)
    rect = pcbnew.PCB_SHAPE(board)
    rect.SetShape(pcbnew.SHAPE_T_RECT)
    rect.SetStart(V(0, 0)); rect.SetEnd(V(W, H))
    rect.SetLayer(pcbnew.Edge_Cuts); rect.SetWidth(mm(0.1))
    board.Add(rect)

    # Anten altına bakır yasağı (ESP32 modül anteni kartın üstünde durur)
    x0, y0 = PLACE["U1"][0] - 1.5, PLACE["U1"][1] - 10.5
    ko = pcbnew.ZONE(board)
    ko.SetIsRuleArea(True)
    ko.SetDoNotAllowCopperPour(True); ko.SetDoNotAllowTracks(True); ko.SetDoNotAllowVias(True)
    ko.SetDoNotAllowPads(False); ko.SetDoNotAllowFootprints(False)
    cu = pcbnew.LSET(); cu.AddLayer(pcbnew.F_Cu); cu.AddLayer(pcbnew.B_Cu)
    ko.SetLayerSet(cu)
    ol = ko.Outline(); ol.NewOutline()
    for px, py in [(x0, max(y0, 0.2)), (x0 + 28.6, max(y0, 0.2)), (x0 + 28.6, y0 + 8.5), (x0, y0 + 8.5)]:
        ol.Append(mm(OX + px), mm(OY + py))
    board.Add(ko)

    # Silkscreen bilgileri
    def silk(text, x, y, size=1.2, layer=pcbnew.F_SilkS):
        t = pcbnew.PCB_TEXT(board)
        t.SetText(text); t.SetPosition(V(x, y)); t.SetLayer(layer)
        t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size))); t.SetTextThickness(mm(size * 0.15))
        board.Add(t)
    silk("VΩ", 6, 6.2, 1.3); silk("COM", 6, 18.2, 1.3); silk("A", 6, 58.2, 1.3)
    silk("KOÇ ELEKTRONİK  Multimetre v2", 40, 79.5, 1.5)
    silk("MAX 30V DC - SEBEKEYE BAGLAMAYIN", 40, 77.0, 1.0)
    silk("MOD", 91.5, 66.3, 1.0); silk("TUT/REL", 93, 76.3, 1.0); silk("OLED: GND VCC SCL SDA", 63, 56, 0.8)

    pcbnew.SaveBoard(PCB_PATH, board)
    return board


def add_gnd_zones(board):
    gnd = board.FindNet("GND")
    for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
        z = pcbnew.ZONE(board)
        z.SetLayer(layer); z.SetNet(gnd)
        z.SetLocalClearance(mm(0.3)); z.SetMinThickness(mm(0.25))
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
        z.SetThermalReliefGap(mm(0.3)); z.SetThermalReliefSpokeWidth(mm(0.4))
        z.SetAssignedPriority(0)
        ol = z.Outline(); ol.NewOutline()
        for px, py in [(0.3, 0.3), (W - 0.3, 0.3), (W - 0.3, H - 0.3), (0.3, H - 0.3)]:
            ol.Append(mm(OX + px), mm(OY + py))
        board.Add(z)


# ---------------------------------------------------------------------------
# Freerouting SES içe aktarma (KiCad 7 Python'da ImportSpecctraSES yalnız GUI'de çalışıyor)
# ---------------------------------------------------------------------------
def tokenize(s):
    return re.findall(r'"[^"]*"|\(|\)|[^\s()]+', s)


def parse(tokens, i=0):
    out = []
    while i < len(tokens):
        t = tokens[i]
        if t == "(":
            sub, i = parse(tokens, i + 1)
            out.append(sub)
        elif t == ")":
            return out, i + 1
        else:
            out.append(t.strip('"'))
            i += 1
    return out, i


def find_all(node, key):
    res = []
    if isinstance(node, list):
        if node and node[0] == key:
            res.append(node)
        for c in node:
            res.extend(find_all(c, key))
    return res


def import_ses(board, ses_path):
    tree, _ = parse(tokenize(open(ses_path, encoding="utf-8").read()))
    routes = find_all(tree, "routes")[0]
    res = find_all(routes, "resolution")[0]
    unit, scale = res[1], float(res[2])
    to_mm = {"um": 1e-3, "mm": 1.0, "mil": 0.0254, "inch": 25.4}[unit] / scale
    layer_map = {"F.Cu": pcbnew.F_Cu, "B.Cu": pcbnew.B_Cu}
    ntrk = nvia = 0
    for netnode in find_all(routes, "net"):
        net = board.FindNet(netnode[1])
        if net is None:
            continue
        for w in find_all(netnode, "wire"):
            path = w[1]
            layer = layer_map[path[1]]
            width = float(path[2]) * to_mm
            pts = [(float(path[k]) * to_mm, -float(path[k + 1]) * to_mm) for k in range(3, len(path) - 1, 2)]
            for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
                t = pcbnew.PCB_TRACK(board)
                t.SetStart(pcbnew.VECTOR2I(mm(x1), mm(y1))); t.SetEnd(pcbnew.VECTOR2I(mm(x2), mm(y2)))
                t.SetWidth(mm(width)); t.SetLayer(layer); t.SetNet(net)
                board.Add(t); ntrk += 1
        for v in find_all(netnode, "via"):
            m = re.search(r"(\d+(?:\.\d+)?):(\d+(?:\.\d+)?)_um", v[1])
            dia, drill = (float(m.group(1)) / 1000, float(m.group(2)) / 1000) if m else (0.8, 0.4)
            via = pcbnew.PCB_VIA(board)
            via.SetPosition(pcbnew.VECTOR2I(mm(float(v[2]) * to_mm), mm(-float(v[3]) * to_mm)))
            via.SetWidth(mm(dia)); via.SetDrill(mm(drill)); via.SetNet(net)
            via.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu)
            board.Add(via); nvia += 1
    return ntrk, nvia


def keepout_circle(board, cx, cy, r):
    import math
    kz = pcbnew.ZONE(board)
    kz.SetIsRuleArea(True)
    kz.SetDoNotAllowCopperPour(True); kz.SetDoNotAllowTracks(False); kz.SetDoNotAllowVias(True)
    kz.SetDoNotAllowPads(False); kz.SetDoNotAllowFootprints(False)
    cu = pcbnew.LSET(); cu.AddLayer(pcbnew.F_Cu); cu.AddLayer(pcbnew.B_Cu)
    kz.SetLayerSet(cu)
    o = kz.Outline(); o.NewOutline()
    for k in range(24):
        ang = 2 * math.pi * k / 24
        o.Append(int(cx + r * math.cos(ang)), int(cy + r * math.sin(ang)))
    board.Add(kz)


def finish(board=None):
    """Son adım: kaplamasız delik çevresi bakır yasağı, değerleri şemayla eşitle, dolgu, DRC."""
    if board is None:
        board = pcbnew.LoadBoard(PCB_PATH)
    vals = {p["ref"]: p["val"] for p in sema_uret.P}
    for fp in board.GetFootprints():
        if fp.GetReference() in vals:
            fp.SetValue(vals[fp.GetReference()])
        if fp.GetReference().startswith("H"):
            continue                                   # montaj deliklerinin yasağı zaten var
        for pad in fp.Pads():
            if pad.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
                pos = pad.GetPosition()
                keepout_circle(board, pos.x, pos.y, pad.GetDrillSize().x / 2 + mm(0.6))
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    pcbnew.SaveBoard(PCB_PATH, board)
    rpt = os.path.join(HERE, "drc_rapor.txt")
    pcbnew.WriteDRCReport(board, rpt, pcbnew.EDA_UNITS_MILLIMETRES, True)
    print("DRC raporu:", rpt)


def route(fr_jar):
    board = build_board()
    dsn = os.path.join(HERE, "multimetre.dsn")
    ses = os.path.join(HERE, "multimetre.ses")
    if not pcbnew.ExportSpecctraDSN(board, dsn):
        raise RuntimeError("DSN dışa aktarılamadı")
    cmd = ["java", "-jar", fr_jar, "-de", dsn, "-do", ses, "-mp", "30", "-mt", "1",
           "--gui.enabled=false", "--api_server.enabled=false"]
    print("Freerouting çalışıyor…")
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=1800)
    if not os.path.exists(ses):
        print(r.stdout[-3000:], r.stderr[-3000:])
        raise RuntimeError("Freerouting SES üretmedi")
    ntrk, nvia = import_ses(board, ses)
    print(f"{ntrk} iz parçası, {nvia} via içe aktarıldı")
    add_gnd_zones(board)
    for f_ in (dsn, ses):
        os.remove(f_)
    finish(board)


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "yonlendir":
        route(sys.argv[2])
    elif len(sys.argv) >= 2 and sys.argv[1] == "bitir":
        finish()
    else:
        build_board()
        print("Yerleşim yazıldı:", PCB_PATH)
