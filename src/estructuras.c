/* ============================================================
 *  estructuras.c  -  M11: Lista y Diccionario
 * ============================================================ */
#include <stdlib.h>
#include <string.h>
#include "estructuras.h"

/* ---------------- Lista ---------------- */

void lista_inicializar(Lista *l)
{
    l->primero = NULL;
    l->ultimo = NULL;
    l->cantidad = 0;
}

CodigoError lista_agregar(Lista *l, void *dato)
{
    NodoLista *n = malloc(sizeof *n);
    if (n == NULL) return ERR_SIN_MEMORIA;
    n->dato = dato;
    n->siguiente = NULL;
    if (l->ultimo == NULL) l->primero = n;
    else                   l->ultimo->siguiente = n;
    l->ultimo = n;
    l->cantidad++;
    return OK;
}

void *lista_quitar(Lista *l, int (*coincide)(const void *dato, const void *clave),
                   const void *clave)
{
    NodoLista *anterior = NULL;
    for (NodoLista *n = l->primero; n != NULL; anterior = n, n = n->siguiente) {
        if (coincide(n->dato, clave)) {
            void *dato = n->dato;
            if (anterior == NULL) l->primero = n->siguiente;
            else                  anterior->siguiente = n->siguiente;
            if (l->ultimo == n) l->ultimo = anterior;
            free(n);
            l->cantidad--;
            return dato;
        }
    }
    return NULL;
}

void lista_destruir(Lista *l, void (*liberar)(void *))
{
    NodoLista *n = l->primero;
    while (n != NULL) {
        NodoLista *sig = n->siguiente;
        if (liberar != NULL) liberar(n->dato);
        free(n);
        n = sig;
    }
    lista_inicializar(l);
}

/* ---------------- Diccionario ---------------- */

unsigned diccionario_hash(const char *clave)
{
    unsigned long h = 5381;                     /* djb2 */
    for (const unsigned char *p = (const unsigned char *)clave; *p; p++)
        h = h * 33u + *p;
    return (unsigned)(h % TAM_DICCIONARIO);
}

void diccionario_inicializar(Diccionario *d)
{
    for (int i = 0; i < TAM_DICCIONARIO; i++) d->cubetas[i] = NULL;
    d->cantidad = 0;
}

CodigoError diccionario_insertar(Diccionario *d, const char *clave, void *valor)
{
    EntradaDic *e = malloc(sizeof *e);
    if (e == NULL) return ERR_SIN_MEMORIA;
    strncpy(e->clave, clave, MAX_ID - 1);
    e->clave[MAX_ID - 1] = '\0';
    e->valor = valor;
    unsigned h = diccionario_hash(e->clave);
    e->siguiente = d->cubetas[h];
    d->cubetas[h] = e;
    d->cantidad++;
    return OK;
}

void *diccionario_buscar(const Diccionario *d, const char *clave)
{
    char k[MAX_ID];
    strncpy(k, clave, MAX_ID - 1);
    k[MAX_ID - 1] = '\0';
    for (EntradaDic *e = d->cubetas[diccionario_hash(k)]; e != NULL; e = e->siguiente)
        if (strcmp(e->clave, k) == 0) return e->valor;
    return NULL;
}

void diccionario_destruir(Diccionario *d, void (*liberar)(void *))
{
    for (int i = 0; i < TAM_DICCIONARIO; i++) {
        EntradaDic *e = d->cubetas[i];
        while (e != NULL) {
            EntradaDic *sig = e->siguiente;
            if (liberar != NULL) liberar(e->valor);
            free(e);
            e = sig;
        }
        d->cubetas[i] = NULL;
    }
    d->cantidad = 0;
}
