/* ============================================================
 *  analizador.h  -  M2: utilidades del análisis de operandos
 *  (diseñadas en la entrega 2; las usa el parser de la entrega 4
 *  y el módulo de datos).
 * ============================================================ */
#ifndef ANALIZADOR_H
#define ANALIZADOR_H

#include "tipos.h"

/* Convierte decimal, 0x.../0X... o ...h a número de 32 bits.
 * Devuelve 1 si es válido y cabe en 32 bits; 0 si no. */
int analizador_texto_a_numero(const char *texto, uint32_t *valor);

/* Código (0..7) de un registro de 32 u 8 bits; -1 si no es registro.
 * 'es_8bits' recibe 1 si el registro es de 8 bits. */
int analizador_codigo_registro(const char *nombre, int *es_8bits);

/* Copia 'origen' en 'destino' convertido a mayúsculas. */
void analizador_mayusculas(char *destino, const char *origen, size_t max);

#endif /* ANALIZADOR_H */
