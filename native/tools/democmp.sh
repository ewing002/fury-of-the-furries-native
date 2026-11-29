#!/bin/bash
# A natív demó és az emulátoros orákulum (emu/demo_oracle3.txt) kockánkénti összevetése; az első N eltérő kockát írja ki.
# Használat: tools/democmp.sh <demó 0..2> [N]
n=${1:-0}; lim=${2:-12}
idx=(52 35 24)
cd "$(dirname "$0")/../build"
G="D:/ai/visszaforditasok/Fury of the Furries"
FURY_DEMO=$n ./fury.exe "$G" 1 5000 "$TEMP/d$n.ppm" > "$TEMP/demo$n.txt"
grep "demo vege" "$TEMP/demo$n.txt"
grep "^D" "$TEMP/demo$n.txt" | sed 's/^D//' > "$TEMP/nat$n.txt"
OR=../../emu/demo_oracle4.txt; [ -f $OR ] || OR=../../emu/demo_oracle3.txt
awk -v L=${idx[$n]} '$10==L { if (seen && $1 < last) exit; seen=1; last=$1; print }' $OR > "$TEMP/ori$n.txt"
echo "orakulum kockak: $(wc -l < "$TEMP/ori$n.txt")"
join "$TEMP/ori$n.txt" "$TEMP/nat$n.txt" | awk -v lim=$lim '$1>=79 && ($3!=$16 || $4!=$17 || $5!=$18 || $6!=$19) { if (c++ < lim) printf "%d in%d O x%d y%d vx%d vy%d st%d | N x%d y%d vx%d vy%d\n",$1,$2,$3,$4,$5,$6,$7,$16,$17,$18,$19 }'
