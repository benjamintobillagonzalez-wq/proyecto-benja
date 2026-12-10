/* ============================================================
 *  referencias.c  -  M5: Tabla de referencias pendientes
 * ============================================================ */
#include <stdlib.h>
#include "referencias.h"

void referencias_inicializar(TablaReferencias *t)
{
    lista_inicializar(&t->entradas);
}

CodigoError referencias_agregar(TablaReferencias *t, const ReferenciaPendiente *ref)
{
    ReferenciaPendiente *copia = malloc(sizeof *copia);
    if (copia == NULL) return ERR_SIN_MEMORIA;
    *copia = *ref;
    if (lista_agregar(&t->entradas, copia) != OK) { free(copia); return ERR_SIN_MEMORIA; }
    return OK;
}

int referencias_no_resueltas(const TablaReferencias *t)
{
    int n = 0;
    for (const NodoLista *k = t->entradas.primero; k != NULL; k = k->siguiente)
        if (!((const ReferenciaPendiente *)k->dato)->resuelta) n++;
    return n;
}

void referencias_destruir(TablaReferencias *t)
{
    lista_destruir(&t->entradas, free);
}
