#!/bin/sh
# Genera pruebas/evidencias.txt con la compilación, las pruebas, la
# comparación contra NASM y las trazas de cada etapa.
# Uso: sh pruebas/generar_evidencias.sh   (desde la carpeta del proyecto)
OUT=pruebas/evidencias.txt
BIN=${BIN:-./ensamblador}
TMP=pruebas/.tmp_evidencias
rm -rf "$TMP"; mkdir -p "$TMP"
NADA="$TMP/salida.txt"          # archivo de salida descartable (en lugar de /dev/null)
{
echo "EVIDENCIAS DEL ENSAMBLADOR IA-32 - $(date '+%Y-%m-%d %H:%M')"
echo
echo "################ 1. Compilación ################"
make clean >/dev/null; make 2>&1
echo
echo "################ 2. Batería de pruebas ################"
sh pruebas/ejecutar_pruebas.sh 2>&1
echo
echo "################ 3. Comparación contra NASM (nasm -f bin -O0) ################"
sh pruebas/comparar_nasm.sh 2>&1
echo
echo "################ 4. Etapa 3: tokens de MOV EAX, [EBX + 4] (opción -t) ################"
echo " lín | col | tipo             | lexema"
$BIN -t pruebas/lex_04_corchetes.asm "$NADA" 2>&1 | grep '|'
echo
echo "################ 5. Etapa 4: parser y código del archivo de prueba (opciones -p y -x) ################"
cat ejemplos/etapa4.asm; echo "---"
$BIN -p ejemplos/etapa4.asm "$NADA" 2>&1 | grep '^Línea'
$BIN -x ejemplos/etapa4.asm "$NADA" 2>&1
echo
echo "################ 6. Etapa 4: errores sintácticos ################"
for f in pruebas/err_e4_*.asm; do printf '%s -> ' "$(tail -n 1 "$f")"; $BIN "$f" "$NADA" 2>&1 | head -1; done
echo
echo "################ 7. Etapa 5: ejemplo del enunciado con backpatching (opción -r) ################"
cat ejemplos/etapa5.asm; echo "---"
$BIN -r ejemplos/etapa5.asm 2>&1
echo
cat ejemplos/etapa5.txt
echo
echo "################ 8. Etapa 5: casos de error ################"
for f in pruebas/err_e5_*.asm; do echo "--- $f"; $BIN "$f" "$NADA" 2>&1; done
echo
echo "################ 9. Programa completo: hola.asm ################"
cat ejemplos/hola.asm; echo "---"
$BIN -r ejemplos/hola.asm 2>&1
echo
cat ejemplos/hola.txt
echo
echo "################ 10. Datos: datos.asm ################"
$BIN ejemplos/datos.asm 2>&1
echo
cat ejemplos/datos.txt
echo
echo "################ 11. Memoria (valgrind) ################"
if command -v valgrind >/dev/null; then
    for f in ejemplos/hola.asm ejemplos/etapa5.asm pruebas/err_e5_varios.asm; do
        printf '%s: ' "$f"
        valgrind --leak-check=full $BIN "$f" "$NADA" 2>&1 | grep -E "All heap blocks|definitely lost" | sed 's/^==[0-9]*== //'
    done
else
    echo "valgrind no está instalado"
fi
} > "$TMP/evidencias.txt"
tr -d '\r' < "$TMP/evidencias.txt" > "$OUT"      # fines de linea uniformes (Windows)
rm -rf "$TMP"
echo "Evidencias escritas en $OUT"
