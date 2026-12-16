#!/usr/bin/env python3
"""
KOÇ Multimetre v2 — şema üretici.
KiCad 7 şeması (multimetre.kicad_sch) + proje dosyası üretir.
EasyEDA Pro:  Dosya → İçe Aktar → KiCad  ile açılır.

Tüm bağlantılar net etiketleriyle yapılır (her pinden kısa tel + etiket),
böylece EasyEDA'da parçaları istediğin gibi taşıyabilirsin, bağlantı bozulmaz.

Çalıştırma:  python3 sema_uret.py
"""
import os
import uuid

G = 1.27  # KiCad ızgarası (mm)
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT_UUID = str(uuid.uuid5(uuid.NAMESPACE_URL, "koc-multimetre-v2"))
_ctr = [0]


def uid():
    _ctr[0] += 1
    return str(uuid.uuid5(uuid.NAMESPACE_URL, f"koc-mm-{_ctr[0]}"))


def f(v):
    s = f"{v:.3f}".rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


FONT = "(effects (font (size 1.27 1.27)))"
FONT_HIDE = "(effects (font (size 1.27 1.27)) hide)"

# ---------------------------------------------------------------------------
# Sembol tanımları. Her sembol: grafik + pin listesi [(no, ad, x, y, açı, uzunluk)]
# Açı: 0 = pin solda (sağa uzanır), 180 = sağda, 270 = üstte, 90 = altta.
# ---------------------------------------------------------------------------
SYMBOLS = {}


def stroke(w=0.254):
    return f"(stroke (width {f(w)}) (type default))"


def sym_box(name, left, right, ref="U", min_w=12.7):
    """Dikdörtgen IC/modül sembolü. left/right: [(no, ad), ...] (None = boşluk)."""
    n = max(len(left), len(right))
    ln = max([len(p[1]) for p in left if p] + [1])
    rn = max([len(p[1]) for p in right if p] + [1])
    w = max(min_w, (ln + rn) * 1.27 + 5.08)
    w = round(w / 5.08 + 0.4999) * 5.08
    top = (n - 1) / 2 * 2.54
    top = round(top / G) * G
    pins = []
    for i, p in enumerate(left):
        if p:
            pins.append((p[0], p[1], -w / 2 - 2.54, top - i * 2.54, 0, 2.54))
    for i, p in enumerate(right):
        if p:
            pins.append((p[0], p[1], w / 2 + 2.54, top - i * 2.54, 180, 2.54))
    h_top = top + 2.54
    h_bot = top - (n - 1) * 2.54 - 2.54
    gfx = (f"(rectangle (start {f(-w/2)} {f(h_top)}) (end {f(w/2)} {f(h_bot)}) "
           f"{stroke()} (fill (type background)))")
    SYMBOLS[name] = dict(ref=ref, gfx=gfx, pins=pins, names=True,
                         ref_at=(-w / 2, h_top + 1.27), val_at=(-w / 2, h_bot - 1.27), ref_ang=0)


def sym_two(name, ref, gfx, p1=("1", "~"), p2=("2", "~"), ln=1.27, span=3.81):
    pins = [(p1[0], p1[1], 0, span, 270, ln), (p2[0], p2[1], 0, -span, 90, ln)]
    SYMBOLS[name] = dict(ref=ref, gfx=gfx, pins=pins, names=False,
                         ref_at=(2.54, 1.27), val_at=(2.54, -1.27), ref_ang=0)


# Direnç
sym_two("R", "R", f"(rectangle (start -1.016 2.54) (end 1.016 -2.54) {stroke()} (fill (type none)))")
# Kondansatör
sym_two("C", "C",
        f"(polyline (pts (xy -2.032 0.762) (xy 2.032 0.762)) {stroke(0.508)} (fill (type none)))"
        f"(polyline (pts (xy -2.032 -0.762) (xy 2.032 -0.762)) {stroke(0.508)} (fill (type none)))",
        ln=3.048)
# Diyot (katot üstte, pin1 = K)
sym_two("D", "D",
        f"(polyline (pts (xy -1.27 -1.27) (xy 1.27 -1.27) (xy 0 1.27) (xy -1.27 -1.27)) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy -1.27 1.27) (xy 1.27 1.27)) {stroke()} (fill (type none)))",
        p1=("1", "K"), p2=("2", "A"), ln=2.54)
# Çift yönlü TVS
sym_two("TVS", "D",
        f"(polyline (pts (xy -1.27 -2.54) (xy 1.27 -2.54) (xy 0 0) (xy -1.27 -2.54)) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy -1.27 2.54) (xy 1.27 2.54) (xy 0 0) (xy -1.27 2.54)) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy -1.778 0.508) (xy -1.27 0) (xy 1.27 0) (xy 1.778 -0.508)) {stroke()} (fill (type none)))",
        ln=1.27, span=3.81)
# Sigorta
sym_two("F", "F",
        f"(rectangle (start -0.762 2.54) (end 0.762 -2.54) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy 0 2.54) (xy 0 -2.54)) {stroke(0.15)} (fill (type none)))")
# Ölçü girişi (banan soket)
SYMBOLS["JACK"] = dict(
    ref="J",
    gfx=f"(circle (center 0 0) (radius 1.524) {stroke()} (fill (type none)))"
        f"(circle (center 0 0) (radius 0.635) {stroke()} (fill (type outline)))",
    pins=[("1", "~", 0, -3.81, 90, 2.286)], names=False,
    ref_at=(2.54, 1.27), val_at=(2.54, -1.27), ref_ang=0)
# Buton
SYMBOLS["SW"] = dict(
    ref="SW",
    gfx=f"(circle (center -2.032 0) (radius 0.508) {stroke()} (fill (type none)))"
        f"(circle (center 2.032 0) (radius 0.508) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy -2.54 1.524) (xy 2.54 1.524)) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy 0 1.524) (xy 0 3.048)) {stroke()} (fill (type none)))",
    pins=[("1", "~", -5.08, 0, 0, 2.54), ("2", "~", 5.08, 0, 180, 2.54)], names=False,
    ref_at=(-2.54, 4.318), val_at=(-2.54, -2.54), ref_ang=0)
# NPN transistör
SYMBOLS["NPN"] = dict(
    ref="Q",
    gfx=f"(polyline (pts (xy 0 1.905) (xy 0 -1.905)) {stroke(0.508)} (fill (type none)))"
        f"(polyline (pts (xy -2.54 0) (xy 0 0)) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy 0 0.635) (xy 2.54 2.54)) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy 0 -0.635) (xy 2.54 -2.54)) {stroke()} (fill (type none)))"
        f"(polyline (pts (xy 1.524 -2.286) (xy 2.54 -2.54) (xy 2.032 -1.524) (xy 1.524 -2.286)) {stroke()} (fill (type outline)))"
        f"(circle (center 1.27 0) (radius 2.8194) {stroke()} (fill (type none)))",
    pins=[("1", "B", -5.08, 0, 0, 2.54), ("3", "C", 2.54, 5.08, 270, 2.54), ("2", "E", 2.54, -5.08, 90, 2.54)],
    names=False, ref_at=(5.08, 1.27), val_at=(5.08, -1.27), ref_ang=0)

# IC / modüller
sym_box("ESP32_DEVKIT",
        [("1", "EN"), ("2", "VP/36"), ("3", "VN/39"), ("4", "D34"), ("5", "D35"), ("6", "D32"), ("7", "D33"),
         ("8", "D25"), ("9", "D26"), ("10", "D27"), ("11", "D14"), ("12", "D12"), ("13", "D13"), ("14", "GND"), ("15", "VIN")],
        [("30", "D23"), ("29", "D22"), ("28", "TX0"), ("27", "RX0"), ("26", "D21"), ("25", "D19"), ("24", "D18"),
         ("23", "D5"), ("22", "TX2/17"), ("21", "RX2/16"), ("20", "D4"), ("19", "D2"), ("18", "D15"), ("17", "GND"), ("16", "3V3")],
        min_w=25.4)
sym_box("ADS1220",
        [("11", "AIN0/REFP1"), ("10", "AIN1"), ("7", "AIN2"), ("6", "AIN3/REFN1"), ("9", "REFP0"), ("8", "REFN0"), ("3", "CLK")],
        [("12", "AVDD"), ("13", "DVDD"), ("1", "SCLK"), ("2", "CS"), ("16", "DIN"), ("15", "DOUT/DRDY"), ("14", "DRDY"),
         ("5", "AVSS"), ("4", "DGND")])
sym_box("OPA2333",
        [("3", "+INA"), ("2", "-INA"), ("5", "+INB"), ("6", "-INB"), ("4", "V-")],
        [("1", "OUTA"), None, ("7", "OUTB"), None, ("8", "V+")])
sym_box("TLV3201",
        [("3", "IN+"), ("4", "IN-"), ("2", "V-")],
        [("1", "OUT"), None, ("5", "V+")])
sym_box("INA226",
        [("10", "IN+"), ("9", "IN-"), ("8", "VBUS"), ("2", "A0"), ("1", "A1")],
        [("6", "VS"), ("5", "SCL"), ("4", "SDA"), ("3", "ALERT"), ("7", "GND")])
sym_box("OLED_SSD1306", [("1", "GND"), ("2", "VCC"), ("3", "SCL"), ("4", "SDA")], [], min_w=15.24)
sym_box("RELAY_SPDT", [("5", "COIL"), ("2", "COIL")], [("1", "COM"), ("3", "NO"), ("4", "NC")])
sym_box("BAV199", [("3", "ORTA")], [("2", "K2"), None, ("1", "A1")], ref="D", min_w=10.16)
sym_box("BUZZER", [("1", "+"), ("2", "-")], [], ref="BZ", min_w=10.16)

# ---------------------------------------------------------------------------
# Parçalar: (ref, sembol, değer, x, y, {pin_no: net}, açıklama)
# Koordinatlar ızgara adımı (×1.27 mm).
# ---------------------------------------------------------------------------
P = []


# Kılıflar (KiCad standart kütüphaneleri + projeye özel "mm" kütüphanesi)
FP_BY_SYM = {
    "R": "Resistor_SMD:R_0805_2012Metric",
    "C": "Capacitor_SMD:C_0805_2012Metric",
    "D": "Diode_SMD:D_SOD-123",
    "TVS": "Diode_SMD:D_SMB",
    "F": "Fuse:Fuseholder_Cylinder-5x20mm_Schurter_0031_8201_Horizontal_Open",
    "JACK": "TestPoint:TestPoint_THTPad_D3.0mm_Drill1.5mm",
    "SW": "Button_Switch_THT:SW_PUSH_6mm",
    "NPN": "Package_TO_SOT_SMD:SOT-23",
    "BAV199": "Package_TO_SOT_SMD:SOT-23",
    "ESP32_DEVKIT": "mm:ESP32_DevKit_V1_30pin",
    "ADS1220": "Package_SO:TSSOP-16_4.4x5mm_P0.65mm",
    "OPA2333": "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm",
    "TLV3201": "Package_TO_SOT_SMD:SOT-23-5",
    "INA226": "Package_SO:VSSOP-10_3x3mm_P0.5mm",
    "OLED_SSD1306": "Connector_PinSocket_2.54mm:PinSocket_1x04_P2.54mm_Vertical",
    "RELAY_SPDT": "Relay_THT:Relay_SPDT_SANYOU_SRD_Series_Form_C",
    "BUZZER": "Buzzer_Beeper:Buzzer_12x9.5RM7.6",
}
FP_BY_REF = {
    "R1": "Resistor_SMD:R_1206_3216Metric",       # 10 MΩ: daha geniş aralık, düşük kaçak
    "R13": "Resistor_SMD:R_2512_6332Metric",      # şönt
    "C5": "Capacitor_SMD:C_1206_3216Metric",
}


def part(ref, sym, val, gx, gy, nets, note=""):
    fp = FP_BY_REF.get(ref, FP_BY_SYM[sym])
    P.append(dict(ref=ref, sym=sym, val=val, x=gx * G, y=gy * G, nets=nets, note=note, fp=fp))


# --- 1) Giriş katı -----------------------------------------------------------
part("J1", "JACK", "COM (siyah)", 20, 30, {"1": "GND"})
part("J2", "JACK", "VΩ (kırmızı)", 36, 30, {"1": "V_IN"})
part("D1", "TVS", "SMBJ30CA", 52, 34, {"1": "V_IN", "2": "GND"})
part("R1", "R", "10M %0.1", 68, 34, {"1": "V_IN", "2": "VDIV"})
part("R2", "R", "510k %0.1", 84, 34, {"1": "VDIV", "2": "GND"})
part("C1", "C", "1nF C0G", 100, 34, {"1": "VDIV", "2": "GND"})
part("D2", "BAV199", "BAV199", 124, 34, {"3": "VDIV", "2": "3V3", "1": "GND"})

part("K1", "RELAY_SPDT", "SRD-05VDC-SL-C (5V röle)", 50, 62,
     {"5": "5V", "2": "RLY_COIL", "1": "V_IN", "3": "R_NODE", "4": "NC_K1"})
part("D4", "D", "1N4148", 22, 62, {"1": "5V", "2": "RLY_COIL"})
part("Q2", "NPN", "SS8050 (SOT-23)", 34, 88, {"1": "Q2_B", "3": "RLY_COIL", "2": "GND"})
part("R12", "R", "1k", 16, 88, {"1": "RELAY_DRV", "2": "Q2_B"})

part("R3", "R", "1k %0.1 25ppm", 84, 62, {"1": "RREF_1K", "2": "R_NODE"})
part("R4", "R", "10k %0.1 25ppm", 102, 62, {"1": "RREF_10K", "2": "R_NODE"})
part("R5", "R", "100k %0.1 25ppm", 120, 62, {"1": "RREF_100K", "2": "R_NODE"})
part("R6", "R", "1M %0.1 25ppm", 138, 62, {"1": "RREF_1M", "2": "R_NODE"})
part("D3", "BAV199", "BAV199", 162, 62, {"3": "R_NODE", "2": "3V3", "1": "GND"})

# --- 2) Analog işleme --------------------------------------------------------
part("U2", "OPA2333", "OPA2333 (çift tampon)", 40, 120,
     {"3": "VDIV", "2": "V_BUF", "1": "V_BUF", "5": "R_NODE", "6": "R_BUF", "7": "R_BUF", "4": "GND", "8": "3V3"})
part("C3", "C", "100nF", 62, 120, {"1": "3V3", "2": "GND"})

part("U4", "TLV3201", "TLV3201 (karşılaştırıcı)", 40, 150,
     {"3": "R_BUF", "4": "VTH", "2": "GND", "1": "CMP_OUT", "5": "3V3"})
part("R7", "R", "10k %0.1", 62, 146, {"1": "3V3", "2": "VTH"})
part("R8", "R", "10k %0.1", 76, 146, {"1": "VTH", "2": "GND"})
part("C6", "C", "100nF", 90, 146, {"1": "VTH", "2": "GND"})
part("C7", "C", "100nF", 102, 146, {"1": "3V3", "2": "GND"})

part("U3", "ADS1220", "ADS1220 (24-bit ADC)", 120, 120,
     {"11": "V_BUF", "10": "R_BUF", "7": "GND", "6": "GND", "9": "GND", "8": "GND", "3": "GND",
      "12": "3V3", "13": "3V3", "1": "SCK", "2": "ADS_CS", "16": "MOSI", "15": "MISO", "14": "ADS_DRDY",
      "5": "GND", "4": "GND"})
part("C4", "C", "100nF", 150, 112, {"1": "3V3", "2": "GND"})
part("C5", "C", "10uF", 160, 112, {"1": "3V3", "2": "GND"})

# --- 3) Akım (A girişi) ------------------------------------------------------
part("J3", "JACK", "A (kırmızı, akım)", 20, 196, {"1": "A_IN"})
part("F1", "F", "1A hızlı 5x20", 34, 200, {"1": "A_IN", "2": "A_FUSED"})
part("R13", "R", "0.1R %1 2512 (şönt)", 46, 200, {"1": "A_FUSED", "2": "GND"})
part("R14", "R", "10R (filtre)", 66, 200, {"1": "A_FUSED", "2": "SENSE_P"})
part("R15", "R", "10R (filtre)", 80, 200, {"1": "GND", "2": "SENSE_N"})
part("C9", "C", "100nF", 92, 200, {"1": "SENSE_P", "2": "SENSE_N"})
part("U5", "INA226", "INA226 (MSOP-10)", 122, 200,
     {"10": "SENSE_P", "9": "SENSE_N", "8": "GND", "2": "GND", "1": "GND",
      "6": "3V3", "5": "SCL", "4": "SDA", "3": "NC_ALERT", "7": "GND"})
part("C8", "C", "100nF", 142, 200, {"1": "3V3", "2": "GND"})

# --- 4) İşlemci ve arayüz ----------------------------------------------------
part("U1", "ESP32_DEVKIT", "ESP32 DevKit V1 (30 pin)", 250, 90, {
    "1": "NC_EN", "2": "NC_VP", "3": "NC_VN", "4": "CMP_OUT", "5": "ADS_DRDY", "6": "BTN_MODE", "7": "BTN_HOLD",
    "8": "BUZ_DRV", "9": "RELAY_DRV", "10": "RREF_1M", "11": "NC_D14", "12": "NC_D12", "13": "RREF_1K",
    "14": "GND", "15": "5V",
    "30": "MOSI", "29": "SCL", "28": "NC_TX0", "27": "NC_RX0", "26": "SDA", "25": "MISO", "24": "SCK",
    "23": "ADS_CS", "22": "RREF_100K", "21": "RREF_10K", "20": "NC_D4", "19": "NC_D2", "18": "NC_D15",
    "17": "GND", "16": "3V3"})

part("U6", "OLED_SSD1306", "OLED 0.96\" SSD1306 I2C", 230, 150,
     {"1": "GND", "2": "3V3", "3": "SCL", "4": "SDA"})
part("SW1", "SW", "MOD", 270, 144, {"1": "BTN_MODE", "2": "GND"})
part("SW2", "SW", "TUT / REL", 270, 156, {"1": "BTN_HOLD", "2": "GND"})
part("BZ1", "BUZZER", "Aktif buzzer 5V", 230, 172, {"1": "5V", "2": "BUZ_NEG"})
part("Q1", "NPN", "SS8050 (SOT-23)", 262, 172, {"1": "Q1_B", "3": "BUZ_NEG", "2": "GND"})
part("R9", "R", "1k", 248, 182, {"1": "BUZ_DRV", "2": "Q1_B"})

NOTES = [
    (6, 14, 2.5, "1) GİRİŞ KATI — VΩ girişi: 10.5 MΩ bölücü (gerilim) + röle ile direnç/kapasite kaynağı"),
    (6, 104, 2.5, "2) TAMPON, KARŞILAŞTIRICI, 24-bit ADC"),
    (6, 180, 2.5, "3) AKIM GİRİŞİ (A) — prob A soketine, maks 0.8 A"),
    (190, 14, 2.5, "4) ESP32, EKRAN, BUTONLAR, BUZZER"),
    (156, 200, 1.8, "UYARI: Yalnızca düşük gerilim DC (≤30 V). ŞEBEKEYE BAĞLAMAYIN."),
    (156, 206, 1.5, "Tüm 3V3/GND/5V hatları ESP32 DevKit'ten. Bağlantılar net etiketleriyle yapılmıştır."),
    (156, 211, 1.5, "R1–R8: %0.1 hassas, düşük sıcaklık katsayılı dirençler."),
    (156, 216, 1.5, "K1 rölesi: VΩ girişini yalnızca Ω/süreklilik/diyot/kapasite modunda R_NODE'a bağlar."),
]


# ---------------------------------------------------------------------------
# Üretim
# ---------------------------------------------------------------------------
def lib_symbol_text(name, s):
    out = [f'(symbol "mm:{name}" (pin_names (offset 0.254){"" if s["names"] else " hide"}) (in_bom yes) (on_board yes)',
           f'(property "Reference" "{s["ref"]}" (at 0 0 0) {FONT})',
           f'(property "Value" "{name}" (at 0 0 0) {FONT})',
           f'(property "Footprint" "" (at 0 0 0) {FONT_HIDE})',
           f'(property "Datasheet" "" (at 0 0 0) {FONT_HIDE})',
           f'(symbol "{name}_0_1" {s["gfx"]})',
           f'(symbol "{name}_1_1"']
    for no, nm, x, y, a, ln in s["pins"]:
        out.append(f'(pin passive line (at {f(x)} {f(y)} {a}) (length {f(ln)}) '
                   f'(name "{nm}" {FONT}) (number "{no}" {FONT}))')
    out.append("))")
    return "\n".join(out)


def esc(t):
    return t.replace("\\", "\\\\").replace('"', '\\"')


def build():
    items = []
    used = sorted({p["sym"] for p in P})
    stub = 2.54
    for p in P:
        s = SYMBOLS[p["sym"]]
        X, Y = p["x"], p["y"]
        rx, ry = s["ref_at"]
        vx, vy = s["val_at"]
        pins_txt = " ".join(f'(pin "{pn[0]}" (uuid {uid()}))' for pn in s["pins"])
        items.append(
            f'(symbol (lib_id "mm:{p["sym"]}") (at {f(X)} {f(Y)} 0) (unit 1) (in_bom yes) (on_board yes) (dnp no) (uuid {uid()})\n'
            f'  (property "Reference" "{p["ref"]}" (at {f(X + rx)} {f(Y - ry)} 0) (effects (font (size 1.27 1.27)) (justify left)))\n'
            f'  (property "Value" "{esc(p["val"])}" (at {f(X + vx)} {f(Y - vy)} 0) (effects (font (size 1.27 1.27)) (justify left)))\n'
            f'  (property "Footprint" "{p["fp"]}" (at {f(X)} {f(Y)} 0) {FONT_HIDE})\n'
            f'  (property "Datasheet" "" (at {f(X)} {f(Y)} 0) {FONT_HIDE})\n'
            f'  {pins_txt}\n'
            f'  (instances (project "multimetre" (path "/{ROOT_UUID}" (reference "{p["ref"]}") (unit 1)))))')
        pin_by_no = {pn[0]: pn for pn in s["pins"]}
        assert set(p["nets"]) == set(pin_by_no), f'{p["ref"]}: pin listesi uyuşmuyor'
        for no, net in p["nets"].items():
            _, _, px, py, a, _ = pin_by_no[no]
            sx, sy = X + px, Y - py
            dx, dy = {0: (-stub, 0), 180: (stub, 0), 270: (0, -stub), 90: (0, stub)}[a]
            ex, ey = sx + dx, sy + dy
            if net.startswith("NC_"):
                items.append(f'(no_connect (at {f(sx)} {f(sy)}) (uuid {uid()}))')
                continue
            items.append(f'(wire (pts (xy {f(sx)} {f(sy)}) (xy {f(ex)} {f(ey)})) (stroke (width 0) (type default)) (uuid {uid()}))')
            ang, just = {0: (180, "right"), 180: (0, "left"), 270: (90, "left"), 90: (270, "right")}[a]
            items.append(f'(label "{net}" (at {f(ex)} {f(ey)} {ang}) (effects (font (size 1.27 1.27)) (justify {just} bottom)) (uuid {uid()}))')
    for gx, gy, sz, t in NOTES:
        items.append(f'(text "{esc(t)}" (at {f(gx*G)} {f(gy*G)} 0) (effects (font (size {sz} {sz}) bold) (justify left bottom)) (uuid {uid()}))')

    libs = "\n".join(lib_symbol_text(n, SYMBOLS[n]) for n in used)
    sch = (f'(kicad_sch (version 20230121) (generator eeschema)\n(uuid {ROOT_UUID})\n(paper "A3")\n'
           f'(title_block (title "KOÇ ELEKTRONİK - ESP32 24-bit Multimetre v2") (date "2026-12-16") (rev "2") '
           f'(company "KOÇ ELEKTRONİK"))\n'
           f'(lib_symbols\n{libs}\n)\n' + "\n".join(items) +
           '\n(sheet_instances (path "/" (page "1")))\n)\n')
    with open(os.path.join(HERE, "multimetre.kicad_sch"), "w", encoding="utf-8") as fh:
        fh.write(sch)
    with open(os.path.join(HERE, "multimetre.kicad_pro"), "w", encoding="utf-8") as fh:
        fh.write('{\n  "meta": { "filename": "multimetre.kicad_pro", "version": 1 },\n'
                 '  "sheets": [ [ "' + ROOT_UUID + '", "" ] ]\n}\n')

    # Malzeme listesi
    rows = {}
    for p in P:
        key = (p["sym"], p["val"])
        rows.setdefault(key, []).append(p["ref"])
    with open(os.path.join(HERE, "malzeme_listesi.csv"), "w", encoding="utf-8") as fh:
        fh.write("Adet;Referans;Değer / Parça\n")
        for (sym, val), refs in sorted(rows.items(), key=lambda kv: kv[1][0]):
            fh.write(f'{len(refs)};{",".join(refs)};{val}\n')

    # Beklenen netler (doğrulama için)
    nets = {}
    for p in P:
        for no, net in p["nets"].items():
            if not net.startswith("NC_"):
                nets.setdefault(net, set()).add(f'{p["ref"]}.{no}')
    return nets


if __name__ == "__main__":
    n = build()
    print(f"{len(P)} parça, {len(n)} net yazıldı -> {HERE}")
