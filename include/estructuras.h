/* ============================================================
 *  estructuras.h  -  M11: estructuras de datos genéricas
 *  Lista enlazada (con puntero al último nodo) y Diccionario
 *  (tabla hash con encadenamiento). Guardan punteros (void *), así
 *  los demás módulos las reutilizan sin duplicar código.
 * ============================================================ */
#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include "tipos.h"

/* ---------------- Lista enlazada ---------------- */
typedef struct NodoLista {
    void             *dato;
    struct NodoLista *siguiente;
} NodoLista;

typedef struct {
    NodoLista *primero;
    NodoLista *ultimo;      /* permite agregar al final en O(1) */
    int        cantidad;
} Lista;

void        lista_inicializar(Lista *l);
CodigoError lista_agregar(Lista *l, void *dato);                 /* al final */
void       *lista_quitar(Lista *l, int (*coincide)(const void *dato, const void *clave),
                         const void *clave);                       /* NULL si no hay */
void        lista_destruir(Lista *l, void (*liberar)(void *));

/* ---------------- Diccionario (tabla hash) ---------------- */
#define TAM_DICCIONARIO 64              /* número de cubetas */

typedef struct EntradaDic {
    char               clave[MAX_ID];
    void              *valor;
    struct EntradaDic *siguiente;       /* encadenamiento en la cubeta */
} EntradaDic;

typedef struct {
    EntradaDic *cubetas[TAM_DICCIONARIO];
    int         cantidad;
} Diccionario;

unsigned    diccionario_hash(const char *clave);
void        diccionario_inicializar(Diccionario *d);
CodigoError diccionario_insertar(Diccionario *d, const char *clave, void *valor);
void       *diccionario_buscar(const Diccionario *d, const char *clave); /* NULL si no existe */
void        diccionario_destruir(Diccionario *d, void (*liberar)(void *));

#endif /* ESTRUCTURAS_H */
