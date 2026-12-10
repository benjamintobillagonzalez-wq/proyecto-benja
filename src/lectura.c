/* ============================================================
 *  lectura.c  -  M1: lectura del archivo fuente (entrega 3)
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lectura.h"
#include "tipos.h"
#include "errores.h"

#define CAPACIDAD_INICIAL 16

int lectura_agregar_linea(ListaLineas *l, const char *texto, size_t numero)
{
    if (l->cantidad == l->capacidad) {
        size_t nueva = (l->capacidad == 0) ? CAPACIDAD_INICIAL : l->capacidad * 2;
        Linea *tmp = realloc(l->items, nueva * sizeof *tmp);
        if (tmp == NULL) return -1;
        l->items = tmp;
        l->capacidad = nueva;
    }
    size_t n = strlen(texto);
    char *copia = malloc(n + 1);
    if (copia == NULL) return -1;
    memcpy(copia, texto, n + 1);
    l->items[l->cantidad].texto = copia;
    l->items[l->cantidad].numero = numero;
    l->cantidad++;
    return 0;
}

int lectura_leer_archivo(const char *ruta, ListaLineas *lista)
{
    lista->items = NULL;
    lista->cantidad = 0;
    lista->capacidad = 0;

    FILE *f = fopen(ruta, "r");
    if (f == NULL) {
        errores_reportar_detalle(ERR_ARCHIVO, 0, ruta);
        return -1;
    }

    char buffer[MAX_LINEA];
    size_t numero = 1;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        size_t n = strlen(buffer);
        int completa = (n > 0 && buffer[n - 1] == '\n') || feof(f);
        if (!completa) {
            /* Línea más larga que el búfer: se descarta el resto (límite documentado). */
            int c;
            while ((c = fgetc(f)) != '\n' && c != EOF) { }
            errores_advertir((int)numero, "línea demasiado larga; se truncó a 1023 caracteres");
        }
        while (n > 0 && (buffer[n - 1] == '\n' || buffer[n - 1] == '\r'))
            buffer[--n] = '\0';
        if (lectura_agregar_linea(lista, buffer, numero) != 0) {
            fclose(f);
            lectura_liberar(lista);
            errores_reportar(ERR_SIN_MEMORIA, (int)numero);
            return -1;
        }
        numero++;
    }
    fclose(f);
    return 0;
}

void lectura_liberar(ListaLineas *l)
{
    for (size_t i = 0; i < l->cantidad; i++) free(l->items[i].texto);
    free(l->items);
    l->items = NULL;
    l->cantidad = 0;
    l->capacidad = 0;
}
