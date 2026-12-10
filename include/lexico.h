/* ============================================================
 *  lexico.h  -  M2a: analizador léxico (entrega 3)
 *  Divide cada línea en tokens y les asigna un tipo. La
 *  clasificación es independiente de que la instrucción sea válida:
 *  el léxico NO decide si los operandos son correctos.
 * ============================================================ */
#ifndef LEXICO_H
#define LEXICO_H

#include "lectura.h"
#include "tokens.h"

/* Agrega a 't' los tokens de la línea, terminando con TOKEN_FIN_LINEA.
 * 0 = bien, -1 = sin memoria. */
int lexico_analizar_linea(const Linea *l, ListaTokens *t);

/* Analiza todas las líneas, en orden. */
int lexico_analizar_todo(const ListaLineas *ls, ListaTokens *t);

/* Comparación sin distinguir mayúsculas contra una tabla de palabras. */
int esta_en_tabla(const char *palabra, const char *const tabla[], size_t n);

/* Validación de números: decimal, 0x... / 0X..., o sufijo h/H. */
int es_numero_valido(const char *texto);

#endif /* LEXICO_H */
