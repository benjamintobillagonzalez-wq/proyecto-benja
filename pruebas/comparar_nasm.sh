#!/bin/sh
# ============================================================
#  Compara el codigo maquina de este ensamblador contra NASM
#  (nasm -f bin -O0). Solo para archivos sin seccion .data ni
#  referencias absolutas: NASM -f bin empieza en la direccion 0,
#  pero los saltos relativos no dependen de la base.
#  Uso (desde la carpeta del proyecto):  sh pruebas/comparar_nasm.sh
#  Requiere nasm y od.
# ============================================================
BIN=${BIN:-./ensamblador}
TMP=pruebas/.tmp_nasm
command -v nasm >/dev/null || { echo "nasm no esta instalado; se omite la comparacion"; exit 0; }
rm -rf "$TMP"
mkdir -p "$TMP"
iguales=0; distintos=0
for f in pruebas/ok_e4_*.asm pruebas/ok_e5_*.asm pruebas/ok_memoria.asm; do
    n=$(basename "$f" .asm)
    [ "$n" = "ok_e5_por_defecto" ] && continue      # JE sin NEAR: NASM -O0 lo hace corto
    nasm -f bin -O0 "$f" -o "$TMP/$n.bin" 2>/dev/null || { echo "  [NASM fallo] $n"; continue; }
    ref=$(od -An -tx1 -v "$TMP/$n.bin" | tr -s ' \n' ' ' | sed 's/^ //; s/ $//' | tr a-f A-F)
    mio=$($BIN -x "$f" "$TMP/$n.txt" 2>/dev/null | tr -d '\r' | tr '\n' ' ' | sed 's/ $//')
    if [ "$ref" = "$mio" ]; then iguales=$((iguales + 1)); echo "  [IGUAL]    $n"
    else distintos=$((distintos + 1)); echo "  [DISTINTO] $n"; echo "    nasm: $ref"; echo "    mio:  $mio"; fi
done
rm -rf "$TMP"
echo "== $iguales iguales, $distintos distintos =="
[ "$distintos" -eq 0 ]
