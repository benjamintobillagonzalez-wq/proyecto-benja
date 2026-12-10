/* ============================================================
 *  ensamblador.c  -  M8: pasada única + backpatching en memoria
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ensamblador.h"
#include "lexico.h"
#include "parser.h"
#include "datos.h"
#include "codificador.h"
#include "salida.h"
#include "errores.h"

void ensamblador_iniciar(Ensamblador *e)
{
    simbolos_inicializar(&e->simbolos);
    referencias_inicializar(&e->referencias);
    lista_inicializar(&e->resultado.codigo);
    lista_inicializar(&e->resultado.datos);
    lista_inicializar(&e->globales);
    e->seccion_actual = SEC_NINGUNA;          /* sin "section": se asume .text */
    e->lc_text = DIR_BASE_TEXT;
    e->lc_data = DIR_BASE_DATA;
    e->traza = stdout;
    e->traza_tokens = e->traza_lineas = e->traza_referencias = 0;
}

/* ---------------- directivas ---------------- */

static void registrar_globales(Ensamblador *e, const LineaAnalizada *la)
{
    char lista[MAX_LINEA];
    strncpy(lista, la->texto_operandos, sizeof lista - 1);
    lista[sizeof lista - 1] = '\0';
    for (char *nombre = strtok(lista, ", "); nombre != NULL; nombre = strtok(NULL, ", ")) {
        char *copia = malloc(strlen(nombre) + 1);
        if (copia == NULL) return;
        strcpy(copia, nombre);
        lista_agregar(&e->globales, copia);
    }
}

static CodigoError procesar_directiva(Ensamblador *e, const LineaAnalizada *la)
{
    if (strcmp(la->mnemonico, "SECTION") == 0)
        return datos_procesar_directiva(la, &e->seccion_actual) < 0 ? ERR_SECCION : OK;
    if (strcmp(la->mnemonico, "GLOBAL") == 0) {
        registrar_globales(e, la);
        return OK;
    }
    if (strcmp(la->mnemonico, "BITS") == 0 && la->ops[0].valor != 32) {
        errores_reportar_detalle(ERR_COMBINACION_NO_SOPORTADA, la->num_linea, "solo se admite BITS 32");
        return ERR_COMBINACION_NO_SOPORTADA;
    }
    return OK;
}

/* ---------------- datos ---------------- */

static CodigoError procesar_dato(Ensamblador *e, const LineaAnalizada *la)
{
    if (e->seccion_actual != SEC_DATA) {
        errores_reportar_detalle(ERR_SECCION, la->num_linea,
                                 "las definiciones de datos deben ir en section .data");
        return ERR_SECCION;
    }
    DatoEnsamblado *d = calloc(1, sizeof *d);
    if (d == NULL) { errores_reportar(ERR_SIN_MEMORIA, la->num_linea); return ERR_SIN_MEMORIA; }
    int n = datos_generar_bytes(la, d->bytes, MAX_BYTES_DATOS);
    if (n < 0) { free(d); return ERR_VALOR_FUERA_RANGO; }
    d->direccion = e->lc_data;
    d->tam = n;
    d->num_linea = la->num_linea;
    if (la->mnemonico[0] == 'R') {                          /* resb 4 */
        snprintf(d->texto, sizeof d->texto, "%.8s %.900s", la->mnemonico, la->texto_operandos);
        for (char *c = d->texto; *c && *c != ' '; c++) *c = (char)(*c - 'A' + 'a');
    } else {                                                /* "Hola", 0 */
        snprintf(d->texto, sizeof d->texto, "%s", la->texto_operandos);
    }
    if (lista_agregar(&e->resultado.datos, d) != OK) { free(d); return ERR_SIN_MEMORIA; }
    e->lc_data += (uint32_t)n;
    return OK;
}

/* ---------------- instrucciones ---------------- */

static void reportar_error_codificacion(CodigoError rc, const LineaAnalizada *la,
                                        const EntradaInstr *v, const uint32_t *dir_etq,
                                        uint32_t lc, const char *etiqueta)
{
    char detalle[MAX_LINEA + 96];
    if (rc == ERR_SALTO_FUERA_RANGO && dir_etq != NULL) {
        int32_t d = (int32_t)(*dir_etq - (lc + (uint32_t)tabla_instr_tamano(v)));
        snprintf(detalle, sizeof detalle, "salto a '%s' de %d bytes", etiqueta, d);
    } else if (rc == ERR_COMBINACION_NO_SOPORTADA) {
        snprintf(detalle, sizeof detalle, "%s (direccionamiento con [esp] requiere SIB)", la->texto_original);
    } else {
        snprintf(detalle, sizeof detalle, "%s", la->texto_original);
    }
    errores_reportar_detalle(rc, la->num_linea, detalle);
}

static CodigoError procesar_instruccion(Ensamblador *e, const TablaInstr *tabla, const LineaAnalizada *la)
{
    if (e->seccion_actual == SEC_DATA) {
        errores_reportar_detalle(ERR_SECCION, la->num_linea, "las instrucciones deben ir en section .text");
        return ERR_SECCION;
    }
    const EntradaInstr *v = tabla_instr_buscar(tabla, la->mnemonico, &la->ops[0], &la->ops[1]);
    if (v == NULL) {
        CodigoError rc = tabla_instr_existe(tabla, la->mnemonico) ? ERR_COMBINACION_NO_SOPORTADA
                                                                  : ERR_INSTR_DESCONOCIDA;
        errores_reportar_detalle(rc, la->num_linea, la->texto_original);
        return rc;
    }

    /* ¿Usa una etiqueta? Si ya está definida (salto hacia atrás) se calcula ya. */
    const char *etiqueta = NULL;
    const uint32_t *dir_etq = NULL;
    for (int k = 0; k < la->num_ops; k++)
        if (la->ops[k].tipo == OP_ETIQUETA) etiqueta = la->ops[k].etiqueta;
    if (etiqueta != NULL) {
        Simbolo *s = simbolos_usar(&e->simbolos, etiqueta);
        if (s == NULL) { errores_reportar(ERR_SIN_MEMORIA, la->num_linea); return ERR_SIN_MEMORIA; }
        if (s->definida) dir_etq = &s->direccion;
    }

    InstruccionEnsamblada instr;
    memset(&instr, 0, sizeof instr);
    int hueco = -1;
    CodigoError rc = codificador_instruccion(v, la, e->lc_text, dir_etq, &instr, &hueco);
    if (rc != OK) {
        reportar_error_codificacion(rc, la, v, dir_etq, e->lc_text, etiqueta);
        return rc;
    }

    /* La copia vive en la lista: la referencia apunta a ella, no a 'instr'. */
    InstruccionEnsamblada *p = malloc(sizeof *p);
    if (p == NULL) { errores_reportar(ERR_SIN_MEMORIA, la->num_linea); return ERR_SIN_MEMORIA; }
    *p = instr;
    p->num_linea = la->num_linea;
    memcpy(p->texto, la->texto_original, sizeof p->texto);
    if (lista_agregar(&e->resultado.codigo, p) != OK) { free(p); return ERR_SIN_MEMORIA; }

    if (hueco >= 0) {                                       /* referencia hacia adelante */
        ReferenciaPendiente ref;
        memset(&ref, 0, sizeof ref);
        strncpy(ref.nombreEtiqueta, etiqueta, MAX_ID - 1);
        ref.instruccion = p;
        ref.posicionDesplazamiento = (uint32_t)hueco;
        ref.direccionSiguienteInstruccion = e->lc_text + (uint32_t)instr.tam;
        ref.tamanoDesplazamiento = (uint8_t)v->tam_imm;
        ref.tipo = (v->formato == FMT_D8) ? REF_REL8 : (v->formato == FMT_D32) ? REF_REL32 : REF_ABS32;
        ref.numeroLinea = (size_t)la->num_linea;
        ref.resuelta = false;
        if (referencias_agregar(&e->referencias, &ref) != OK) {
            errores_reportar(ERR_SIN_MEMORIA, la->num_linea);
            return ERR_SIN_MEMORIA;
        }
    }
    e->lc_text += (uint32_t)instr.tam;
    return OK;
}

CodigoError ensamblador_procesar_linea(Ensamblador *e, const TablaInstr *tabla, const LineaAnalizada *la)
{
    if (la->tiene_etiqueta) {
        int en_datos = (la->tipo == LIN_DATO) || (e->seccion_actual == SEC_DATA);
        simbolos_definir(&e->simbolos, la->etiqueta,
                         en_datos ? e->lc_data : e->lc_text,
                         en_datos ? SEC_DATA : SEC_TEXT, (size_t)la->num_linea);
    }
    switch (la->tipo) {
    case LIN_DIRECTIVA:   return procesar_directiva(e, la);
    case LIN_DATO:        return procesar_dato(e, la);
    case LIN_INSTRUCCION: return procesar_instruccion(e, tabla, la);
    case LIN_VACIA:       return OK;
    }
    return OK;
}

/* ---------------- fase 2: backpatching ---------------- */

CodigoError ensamblador_resolver_referencias(Ensamblador *e)
{
    CodigoError resultado = OK;
    for (NodoLista *k = e->referencias.entradas.primero; k != NULL; k = k->siguiente) {   /* paso 1 */
        ReferenciaPendiente *ref = k->dato;
        Simbolo *s = simbolos_buscar(&e->simbolos, ref->nombreEtiqueta);                 /* paso 2 */
        if (s == NULL || !s->definida) {                                                 /* paso 3 */
            char detalle[MAX_ID + 8];
            snprintf(detalle, sizeof detalle, "'%s'", ref->nombreEtiqueta);
            errores_reportar_detalle(ERR_SIMBOLO_INDEFINIDO, (int)ref->numeroLinea, detalle);
            resultado = ERR_SIMBOLO_INDEFINIDO;
            continue;
        }
        s->usada = true;                                                                 /* paso 4 */
        CodigoError rc = codificador_parchar(ref->instruccion, ref->posicionDesplazamiento,  /* 5-8 */
                                             ref->tamanoDesplazamiento, ref->tipo,
                                             s->direccion, ref->direccionSiguienteInstruccion);
        if (rc != OK) {
            char detalle[MAX_ID + 64];
            int32_t d = (int32_t)(s->direccion - ref->direccionSiguienteInstruccion);
            snprintf(detalle, sizeof detalle, "salto a '%s' de %d bytes", ref->nombreEtiqueta, d);
            errores_reportar_detalle(rc, (int)ref->numeroLinea, detalle);
            resultado = rc;
            continue;
        }
        ref->resuelta = true;                                                            /* paso 9 */
    }
    if (resultado == OK && referencias_no_resueltas(&e->referencias) > 0)
        resultado = ERR_SIMBOLO_INDEFINIDO;
    return resultado;
}

/* ---------------- flujo completo ---------------- */

static void validar_globales(Ensamblador *e)
{
    for (NodoLista *k = e->globales.primero; k != NULL; k = k->siguiente) {
        const char *nombre = k->dato;
        Simbolo *s = simbolos_buscar(&e->simbolos, nombre);
        if (s != NULL && s->definida) {
            s->usada = true;                    /* punto de entrada: no se advierte */
        } else {
            char msg[MAX_ID + 64];
            snprintf(msg, sizeof msg, "'%s' se declaró con global pero no está definida", nombre);
            errores_advertir(0, msg);
        }
    }
}

CodigoError ensamblador_ejecutar(Ensamblador *e, const TablaInstr *tabla, const ListaLineas *lineas)
{
    /* ---- FASE 1: una sola lectura de las líneas ---- */
    for (size_t i = 0; i < lineas->cantidad; i++) {
        ListaTokens tokens;
        tokens_inicializar(&tokens);
        if (lexico_analizar_linea(&lineas->items[i], &tokens) != 0) {
            errores_reportar(ERR_SIN_MEMORIA, (int)lineas->items[i].numero);
            tokens_liberar(&tokens);
            break;
        }
        if (e->traza_tokens) salida_imprimir_tokens(e->traza, &tokens);

        LineaAnalizada la;
        if (parser_analizar_instruccion(tokens.items, tokens.cantidad, &la) == OK) {
            if (e->traza_lineas) salida_imprimir_linea(e->traza, &la);
            ensamblador_procesar_linea(e, tabla, &la);
        }
        tokens_liberar(&tokens);
    }

    /* ---- FASE 2: backpatching en memoria ---- */
    if (e->traza_referencias)
        salida_imprimir_referencias(e->traza, &e->referencias, "antes del backpatching");
    CodigoError rc = ensamblador_resolver_referencias(e);
    if (e->traza_referencias)
        salida_imprimir_referencias(e->traza, &e->referencias, "después del backpatching");

    validar_globales(e);
    simbolos_reportar_sin_uso(&e->simbolos);
    return (errores_total() > 0 && rc == OK) ? ERR_SINTAXIS : rc;
}

void ensamblador_destruir(Ensamblador *e)
{
    simbolos_destruir(&e->simbolos);
    referencias_destruir(&e->referencias);
    lista_destruir(&e->resultado.codigo, free);
    lista_destruir(&e->resultado.datos, free);
    lista_destruir(&e->globales, free);
}
