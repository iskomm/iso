#!/bin/sh
# Üretim dosyaları: Gerber + delik (JLCPCB/PCBWay için zip), dizgi koordinatları, kart görselleri, EasyEDA zip.
set -e
cd "$(dirname "$0")"
OUT=uretim
rm -rf "$OUT" && mkdir -p "$OUT/gerber"

kicad-cli pcb export gerbers --layers F.Cu,B.Cu,F.Paste,B.Paste,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts \
  --subtract-soldermask --use-drill-file-origin -o "$OUT/gerber/" multimetre.kicad_pcb
kicad-cli pcb export drill --format excellon --excellon-separate-th --generate-map --map-format gerberx2 \
  -o "$OUT/gerber/" multimetre.kicad_pcb
(cd "$OUT/gerber" && zip -q ../multimetre_gerber.zip ./*)

kicad-cli pcb export pos --side both --format csv --units mm --smd-only -o "$OUT/dizgi_koordinat.csv" multimetre.kicad_pcb
kicad-cli pcb export pdf --layers F.Cu,F.SilkS,Edge.Cuts -o "$OUT/kart_ust.pdf" multimetre.kicad_pcb
kicad-cli pcb export pdf --layers B.Cu,B.SilkS,Edge.Cuts --mirror -o "$OUT/kart_alt.pdf" multimetre.kicad_pcb
kicad-cli sch export pdf -o "$OUT/sema.pdf" multimetre.kicad_sch
cp malzeme_listesi.csv "$OUT/"

rm -f multimetre_easyeda.zip
zip -q -r multimetre_easyeda.zip multimetre.kicad_pro multimetre.kicad_sch multimetre.kicad_pcb fp-lib-table mm.pretty
echo "Tamam: $OUT/ ve multimetre_easyeda.zip"
