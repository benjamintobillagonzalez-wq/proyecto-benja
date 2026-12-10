/* ============================================================
 *  ensamblador.h  -  M8: núcleo del ensamblador (pasada única)
 *
 *  FASE 1: recorre las líneas UNA vez (léxico -> parser -> tabla ->
 *          codificador). Registra etiquetas, genera bytes y, si una
 *          instrucción usa una etiqueta aún no definida, deja un hueco
 *          en ceros y lo anota en la Tabla de referencias pendientes.
 *  FASE 2: en memoria, ensamblador_resolver_referencias completa los
 *          huecos (backpatching). El archivo fuente no se vuelve a leer.
 * ============================================================ */
#ifndef ENSAMBLADOR_H
#define ENSAMBLADOR_H

#include <stdio.h>
#include "tipos.h"
#include "estructuras.h"
#include "lectura.h"
#include "simbolos.h"
#include "referencias.h"
#include "tabla_instr.h"

typedef struct {
    Lista codigo;               /* InstruccionEnsamblada* en orden (.text) */
    Lista datos;                /* DatoEnsamblado* en orden (.data)        */
} ResultadoEnsamblado;

typedef struct {
    TablaSimbolos       simbolos;
    TablaReferencias    referencias;       /* Tabla de referencias pendientes */
    ResultadoEnsamblado resultado;
    Seccion             seccion_actual;
    uint32_t            lc_text;           /* contador de ubicación de .text  */
    uint32_t            lc_data;           /* contador de ubicación de .data  */
    Lista               globales;          /* nombres declarados con global   */
    /* Trazas para las evidencias de cada etapa (opciones -t, -p, -r) */
    FILE               *traza;
    int                 traza_tokens, traza_lineas, traza_referencias;
} Ensamblador;

void        ensamblador_iniciar(Ensamblador *e);

/* Procesa una línea ya analizada (fase 1). */
CodigoError ensamblador_procesar_linea(Ensamblador *e, const TablaInstr *tabla,
                                       const LineaAnalizada *linea);

/* Fase 2: backpatching de todas las referencias pendientes. */
CodigoError ensamblador_resolver_referencias(Ensamblador *e);

/* Fase 1 completa + fase 2 + validación final (globales, etiquetas sin usar). */
CodigoError ensamblador_ejecutar(Ensamblador *e, const TablaInstr *tabla, const ListaLineas *lineas);

void        ensamblador_destruir(Ensamblador *e);

#endif /* ENSAMBLADOR_H */
