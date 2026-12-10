/* ============================================================
 *  referencias.h  -  M5: Tabla de referencias pendientes (entrega 5)
 *  Cada entrada es un uso de una etiqueta que todavía no estaba
 *  definida cuando se codificó la instrucción. Se registra en la
 *  fase 1 y se resuelve (backpatching) en la fase 2.
 * ============================================================ */
#ifndef REFERENCIAS_H
#define REFERENCIAS_H

#include "tipos.h"
#include "estructuras.h"

typedef struct {
    char     nombreEtiqueta[MAX_ID];
    InstruccionEnsamblada *instruccion;     /* instrucción que contiene el hueco (nodo estable) */
    uint32_t posicionDesplazamiento;        /* índice del hueco dentro de instruccion->bytes    */
    uint32_t direccionSiguienteInstruccion; /* instruccion->direccion + instruccion->tam        */
    uint8_t  tamanoDesplazamiento;          /* 1 (rel8) o 4 (rel32 / abs32)                     */
    TipoReferencia tipo;                    /* REF_REL8, REF_REL32 o REF_ABS32                  */
    size_t   numeroLinea;                   /* línea del fuente donde está la referencia        */
    bool     resuelta;                      /* false al registrarla; true tras escribir bytes   */
} ReferenciaPendiente;

typedef struct {
    Lista entradas;                         /* ReferenciaPendiente* en orden de aparición */
} TablaReferencias;

void        referencias_inicializar(TablaReferencias *t);
CodigoError referencias_agregar(TablaReferencias *t, const ReferenciaPendiente *ref);  /* copia */
int         referencias_no_resueltas(const TablaReferencias *t);
void        referencias_destruir(TablaReferencias *t);

#endif /* REFERENCIAS_H */
