/* ============================================================
 *  simbolos.c  -  M4: tabla de símbolos (entrega 5)
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "simbolos.h"
#include "errores.h"

void simbolos_inicializar(TablaSimbolos *t)
{
    diccionario_inicializar(&t->indice);
    lista_inicializar(&t->orden);
}

static Simbolo *crear(TablaSimbolos *t, const char *nombre)
{
    Simbolo *s = calloc(1, sizeof *s);
    if (s == NULL) return NULL;
    strncpy(s->nombre, nombre, MAX_ID - 1);
    if (diccionario_insertar(&t->indice, s->nombre, s) != OK) { free(s); return NULL; }
    if (lista_agregar(&t->orden, s) != OK) return NULL;
    return s;
}

CodigoError simbolos_definir(TablaSimbolos *t, const char *nombre, uint32_t dir,
                             Seccion sec, size_t linea)
{
    Simbolo *s = diccionario_buscar(&t->indice, nombre);
    if (s != NULL && s->definida) {
        char detalle[160];
        snprintf(detalle, sizeof detalle, "'%s' ya está definida en la línea %lu", nombre, (unsigned long)s->linea);
        errores_reportar_detalle(ERR_SIMBOLO_DUPLICADO, (int)linea, detalle);
        return ERR_SIMBOLO_DUPLICADO;
    }
    if (s == NULL && (s = crear(t, nombre)) == NULL) {
        errores_reportar(ERR_SIN_MEMORIA, (int)linea);
        return ERR_SIN_MEMORIA;
    }
    s->direccion = dir;
    s->seccion = sec;
    s->definida = true;
    s->linea = linea;
    return OK;
}

Simbolo *simbolos_usar(TablaSimbolos *t, const char *nombre)
{
    Simbolo *s = diccionario_buscar(&t->indice, nombre);
    if (s == NULL && (s = crear(t, nombre)) == NULL) return NULL;
    s->usada = true;
    return s;
}

Simbolo *simbolos_buscar(const TablaSimbolos *t, const char *nombre)
{
    return diccionario_buscar(&t->indice, nombre);
}

int simbolos_reportar_sin_uso(const TablaSimbolos *t)
{
    int n = 0;
    for (const NodoLista *k = t->orden.primero; k != NULL; k = k->siguiente) {
        const Simbolo *s = k->dato;
        if (s->definida && !s->usada) {
            char msg[160];
            snprintf(msg, sizeof msg, "la etiqueta '%s' está definida pero nunca se usa", s->nombre);
            errores_advertir((int)s->linea, msg);
            n++;
        }
    }
    return n;
}

void simbolos_destruir(TablaSimbolos *t)
{
    diccionario_destruir(&t->indice, NULL);    /* los símbolos se liberan con la lista */
    lista_destruir(&t->orden, free);
}
