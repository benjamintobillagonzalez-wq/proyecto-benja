/* ============================================================
 *  salida.h  -  M9: archivo de resultados y trazas
 *  El archivo de salida tiene cuatro partes (como el ejemplo de la
 *  parte 1): tabla de símbolos, mapa de .data, mapa de .text y el
 *  código máquina continuo en hexadecimal. Se escribe al final,
 *  cuando ya no quedan huecos.
 * ============================================================ */
#ifndef SALIDA_H
#define SALIDA_H

#include <stdio.h>
#include "tipos.h"
#include "tokens.h"
#include "simbolos.h"
#include "referencias.h"
#include "ensamblador.h"

CodigoError salida_abrir(FILE **f, const char *ruta);
void salida_escribir_simbolos(FILE *f, const TablaSimbolos *t);
void salida_escribir_datos(FILE *f, const ResultadoEnsamblado *res);
void salida_escribir_codigo(FILE *f, const ResultadoEnsamblado *res);
void salida_escribir_hex_continuo(FILE *f, const ResultadoEnsamblado *res);

/* Escribe las cuatro partes y cierra el archivo. */
CodigoError salida_generar(const char *ruta, const char *fuente,
                           const TablaSimbolos *t, const ResultadoEnsamblado *res);

/* Bytes de una instrucción en hexadecimal: "B8 0A 00 00 00" (entrega 4). */
void salida_imprimir_hex(FILE *f, const InstruccionEnsamblada *i);

/* Trazas para evidencias: tokens (entrega 3), líneas analizadas (entrega 4)
 * y Tabla de referencias pendientes (entrega 5). */
void salida_imprimir_tokens(FILE *f, const ListaTokens *t);
void salida_imprimir_linea(FILE *f, const LineaAnalizada *l);
void salida_imprimir_referencias(FILE *f, const TablaReferencias *t, const char *titulo);

#endif /* SALIDA_H */
