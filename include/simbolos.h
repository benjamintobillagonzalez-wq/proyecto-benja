/* ============================================================
 *  simbolos.h  -  M4: tabla de símbolos (entrega 5)
 *  Diccionario (búsqueda por nombre) + Lista (orden de aparición).
 *  Cada símbolo guarda su dirección, si ya se definió y si se usó.
 * ============================================================ */
#ifndef SIMBOLOS_H
#define SIMBOLOS_H

#include "tipos.h"
#include "estructuras.h"

typedef struct {
    char     nombre[MAX_ID];
    uint32_t direccion;        /* válida solo si definida == true                 */
    Seccion  seccion;
    bool     definida;         /* ya apareció "NOMBRE:"                           */
    bool     usada;            /* alguna instrucción la referencia                */
    size_t   linea;            /* línea donde se definió (0 si no se ha definido) */
} Simbolo;

typedef struct {
    Diccionario indice;        /* nombre -> Simbolo*  (O(1))      */
    Lista       orden;         /* Simbolo* en orden de aparición  */
} TablaSimbolos;

void           simbolos_inicializar(TablaSimbolos *t);

/* Registra la etiqueta con la dirección actual. Si ya estaba definida
 * reporta ERR_SIMBOLO_DUPLICADO y conserva la primera dirección. */
CodigoError    simbolos_definir(TablaSimbolos *t, const char *nombre, uint32_t dir,
                                Seccion sec, size_t linea);

/* Busca la etiqueta; si no existe la crea con definida = false.
 * Marca usada = true. NULL solo si no hay memoria. */
Simbolo       *simbolos_usar(TablaSimbolos *t, const char *nombre);

/* Busca por nombre; NULL si no existe. */
Simbolo       *simbolos_buscar(const TablaSimbolos *t, const char *nombre);

/* Una advertencia por cada etiqueta definida y no usada. Devuelve cuántas. */
int            simbolos_reportar_sin_uso(const TablaSimbolos *t);

void           simbolos_destruir(TablaSimbolos *t);

#endif /* SIMBOLOS_H */
