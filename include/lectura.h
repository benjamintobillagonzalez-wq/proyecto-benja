/* ============================================================
 *  lectura.h  -  M1: módulo de lectura del archivo fuente (entrega 3)
 *  Abre el archivo, lo lee línea por línea y guarda cada línea en
 *  memoria dinámica junto con su número. NO interpreta el contenido.
 *  El archivo se lee una sola vez; el ensamblador recorre después la
 *  ListaLineas en orden (pasada única).
 * ============================================================ */
#ifndef LECTURA_H
#define LECTURA_H

#include <stddef.h>

typedef struct {
    char   *texto;      /* línea completa, memoria dinámica, sin '\n' */
    size_t  numero;     /* número de línea (empieza en 1)             */
} Linea;

typedef struct {
    Linea  *items;      /* arreglo dinámico de líneas */
    size_t  cantidad;   /* líneas usadas              */
    size_t  capacidad;  /* espacio reservado          */
} ListaLineas;

/* Abre, lee todas las líneas y las guarda. 0 = bien, -1 = error. */
int  lectura_leer_archivo(const char *ruta, ListaLineas *lista);

/* Copia el texto (malloc) y crece el arreglo (realloc al doble) si hace falta. */
int  lectura_agregar_linea(ListaLineas *l, const char *texto, size_t numero);

/* Libera cada texto y después el arreglo. */
void lectura_liberar(ListaLineas *l);

#endif /* LECTURA_H */
