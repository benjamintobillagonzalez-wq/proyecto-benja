/* ============================================================
 *  datos.h  -  M6: directivas de sección y definición de datos
 *  section .data / .text; db, dw, dd (cadenas en ASCII, números en
 *  little-endian) y resb, resw, resd (bytes en cero).
 * ============================================================ */
#ifndef DATOS_H
#define DATOS_H

#include "tipos.h"

/* Si la línea es "section X", actualiza *seccion y devuelve 1.
 * Devuelve 0 si no es section, -1 si la sección no se reconoce (ya reportado). */
int datos_procesar_directiva(const LineaAnalizada *linea, Seccion *seccion);

/* Bytes que ocupa una definición de datos; -1 si hay error. */
int datos_calcular_tamano(const LineaAnalizada *linea);

/* Genera los bytes en 'destino' (máximo 'max'). Devuelve cuántos escribió,
 * o -1 si hubo error (ya reportado con su número de línea). */
int datos_generar_bytes(const LineaAnalizada *linea, uint8_t *destino, int max);

#endif /* DATOS_H */
