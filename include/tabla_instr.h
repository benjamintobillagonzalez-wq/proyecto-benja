/* ============================================================
 *  tabla_instr.h  -  M3: tabla de equivalencia de instrucciones
 *  Diccionario (clave: mnemónico) cuyos valores son Listas de
 *  variantes EntradaInstr. El codificador solo conoce FORMATOS;
 *  agregar una instrucción es agregar filas a esta tabla.
 * ============================================================ */
#ifndef TABLA_INSTR_H
#define TABLA_INSTR_H

#include "tipos.h"
#include "estructuras.h"

typedef struct {
    Diccionario por_mnemonico;     /* mnemónico -> Lista de EntradaInstr* */
} TablaInstr;

CodigoError tabla_instr_inicializar(TablaInstr *t);

/* Variante que coincide con el mnemónico y los operandos, o NULL.
 * Compara tipos, registro fijo (forma corta de EAX) y, para un operando
 * etiqueta, su tamaño (SHORT = 8 bits, por defecto/NEAR = 32 bits). */
const EntradaInstr *tabla_instr_buscar(const TablaInstr *t, const char *mnemonico,
                                       const Operando *op1, const Operando *op2);

/* 1 si el mnemónico existe con cualquier combinación de operandos. */
int  tabla_instr_existe(const TablaInstr *t, const char *mnemonico);

/* Tamaño de la instrucción sin desplazamiento de memoria. */
int  tabla_instr_tamano(const EntradaInstr *entrada);

void tabla_instr_destruir(TablaInstr *t);

#endif /* TABLA_INSTR_H */
