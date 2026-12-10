#!/bin/sh
# ============================================================
#  Bateria de pruebas del ensamblador
#   lex_*.asm  + .tokens      -> tipos y lexemas que debe dar el lexico (-t)
#   ok_*.asm   + .esperado    -> codigo maquina esperado (-x), sin errores
#              [+ .advertencia]  texto que debe aparecer en las advertencias
#   err_*.asm  + .esperado    -> texto que debe aparecer en los errores;
#                                el programa debe terminar con codigo 1
#  Uso (desde la carpeta del proyecto):  sh pruebas/ejecutar_pruebas.sh
#  Funciona en Linux, macOS y Windows (Git Bash / MSYS2): los fines de
#  linea CRLF de Windows se eliminan antes de comparar.
# ============================================================
BIN=${BIN:-./ensamblador}
DIR=pruebas
TMP=$DIR/.tmp_pruebas
rm -rf "$TMP"
mkdir -p "$TMP"
pasan=0; fallan=0

bien() { pasan=$((pasan + 1)); printf '  [OK]    %s\n' "$1"; }
mal()  { fallan=$((fallan + 1)); printf '  [FALLA] %s\n' "$1"; }
sin_cr() { tr -d '\r' < "$1"; }                 # quita los \r de Windows

echo "== Etapa 3: analisis lexico =="
for f in "$DIR"/lex_*.asm; do
    n=$(basename "$f" .asm)
    $BIN -t "$f" "$TMP/salida.txt" 2>/dev/null | tr -d '\r' \
        | awk -F' [|] ' 'NF >= 3 { sub(/ +$/, "", $3); print $3 ($4 == "" ? "" : " " $4) }' > "$TMP/$n.out"
    sin_cr "$DIR/$n.tokens" > "$TMP/$n.esp"
    if diff "$TMP/$n.out" "$TMP/$n.esp" >/dev/null; then bien "$n"
    else mal "$n"; diff "$TMP/$n.out" "$TMP/$n.esp" | head -5; fi
done
if $BIN noexiste.asm "$TMP/x.txt" 2>"$TMP/err.txt"; then mal "lex_19_archivo_inexistente"
elif grep -q "no se pudo abrir" "$TMP/err.txt"; then bien "lex_19_archivo_inexistente"
else mal "lex_19_archivo_inexistente"; fi

echo "== Casos validos (codigo maquina) =="
for f in "$DIR"/ok_*.asm; do
    n=$(basename "$f" .asm)
    if $BIN -x "$f" "$TMP/$n.txt" > "$TMP/$n.raw" 2> "$TMP/$n.err"; then rc=0; else rc=1; fi
    sin_cr "$TMP/$n.raw" > "$TMP/$n.out"
    sin_cr "$DIR/$n.esperado" > "$TMP/$n.esp"
    if [ $rc -eq 0 ] && diff "$TMP/$n.out" "$TMP/$n.esp" >/dev/null; then
        if [ -f "$DIR/$n.advertencia" ] && ! grep -qF "$(sin_cr "$DIR/$n.advertencia")" "$TMP/$n.err"; then
            mal "$n (falta la advertencia)"
        else
            bien "$n"
        fi
    else
        mal "$n"; diff "$TMP/$n.out" "$TMP/$n.esp" | head -5; head -3 "$TMP/$n.err"
    fi
done

echo "== Casos de error =="
for f in "$DIR"/err_*.asm; do
    n=$(basename "$f" .asm)
    if $BIN "$f" "$TMP/$n.txt" > /dev/null 2> "$TMP/$n.err"; then
        mal "$n (debia terminar con error)"
    elif grep -qF "$(sin_cr "$DIR/$n.esperado")" "$TMP/$n.err"; then
        bien "$n"
    else
        mal "$n"; head -3 "$TMP/$n.err"
    fi
done

rm -rf "$TMP"
echo "== Resultado: $pasan pasan, $fallan fallan =="
[ "$fallan" -eq 0 ]
