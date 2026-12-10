/* ============================================================
 *  datos.c  -  M6: directivas y definición de datos
 *  El parser ya validó la forma de la línea; aquí se recorre
 *  texto_operandos ("\"Hola\", 0") y se generan los bytes.
 * ============================================================ */
#include <stdio.h>
#include <string.h>
#include "datos.h"
#include "analizador.h"
#include "codificador.h"
#include "errores.h"

int datos_procesar_directiva(const LineaAnalizada *l, Seccion *seccion)
{
    if (l->tipo != LIN_DIRECTIVA || strcmp(l->mnemonico, "SECTION") != 0) return 0;
    const char *nombre = l->ops[0].etiqueta;
    char m[MAX_ID];
    analizador_mayusculas(m, nombre, MAX_ID);
    if (strcmp(m, ".DATA") == 0)      *seccion = SEC_DATA;
    else if (strcmp(m, ".TEXT") == 0) *seccion = SEC_TEXT;
    else {
        char detalle[128];
        snprintf(detalle, sizeof detalle, "solo se admiten .data y .text, no '%s'", nombre);
        errores_reportar_detalle(ERR_SECCION, l->num_linea, detalle);
        return -1;
    }
    return 1;
}

static int tam_unidad(const char *dir)
{
    char c = (dir[0] == 'R') ? dir[3] : dir[1];      /* DB/RESB -> B, DW/RESW -> W, DD/RESD -> D */
    return (c == 'B') ? 1 : (c == 'W') ? 2 : 4;
}

static int cabe(uint32_t v, int tam)
{
    if (tam == 1) return v <= 0xFFu || v >= 0xFFFFFF80u;
    if (tam == 2) return v <= 0xFFFFu || v >= 0xFFFF8000u;
    return 1;
}

/* Recorre los elementos separados por comas (fuera de comillas). Si destino
 * es NULL solo cuenta. Devuelve el total de bytes o -1. */
static int procesar(const LineaAnalizada *l, uint8_t *destino, int max)
{
    const char *p = l->texto_operandos;
    int unidad = tam_unidad(l->mnemonico);
    int total = 0;

    if (l->mnemonico[0] == 'R') {                     /* resb / resw / resd n */
        uint32_t n;
        if (!analizador_texto_a_numero(p, &n) || n > (uint32_t)MAX_BYTES_DATOS) {
            errores_reportar_detalle(ERR_VALOR_FUERA_RANGO, l->num_linea, "reserva demasiado grande");
            return -1;
        }
        total = (int)n * unidad;
        if (total > max) {
            errores_reportar_detalle(ERR_VALOR_FUERA_RANGO, l->num_linea, "reserva demasiado grande");
            return -1;
        }
        if (destino != NULL) memset(destino, 0, (size_t)total);
        return total;
    }

    while (*p) {
        while (*p == ' ') p++;
        if (*p == '"' || *p == '\'') {                 /* cadena: un byte por carácter */
            char q = *p++;
            int inicio = total;
            while (*p && *p != q) {
                if (total >= max) goto grande;
                if (destino) destino[total] = (uint8_t)*p;
                total++; p++;
            }
            if (*p == q) p++;
            while ((total - inicio) % unidad != 0) {     /* dw/dd: completar con ceros */
                if (total >= max) goto grande;
                if (destino) destino[total] = 0;
                total++;
            }
        } else {                                       /* número, con signo opcional */
            int neg = 0;
            if (*p == '-') { neg = 1; p++; }
            char num[64];
            int k = 0;
            while (*p && *p != ',' && *p != ' ' && k < 63) num[k++] = *p++;
            num[k] = '\0';
            uint32_t v;
            if (!analizador_texto_a_numero(num, &v) || (neg && v > 0x80000000u)) {
                errores_reportar_detalle(ERR_VALOR_FUERA_RANGO, l->num_linea, num);
                return -1;
            }
            if (neg) v = (uint32_t)(-(int64_t)v);
            if (!cabe(v, unidad)) {
                char detalle[96];
                snprintf(detalle, sizeof detalle, "%s%s no cabe en %d byte(s)", neg ? "-" : "", num, unidad);
                errores_reportar_detalle(ERR_VALOR_FUERA_RANGO, l->num_linea, detalle);
                return -1;
            }
            if (total + unidad > max) goto grande;
            if (destino) codificador_little_endian(v, unidad, destino + total);
            total += unidad;
        }
        while (*p == ' ') p++;
        if (*p == ',') p++;
    }
    return total;

grande:
    errores_reportar_detalle(ERR_VALOR_FUERA_RANGO, l->num_linea, "definición de datos demasiado grande");
    return -1;
}

int datos_calcular_tamano(const LineaAnalizada *l)
{
    return procesar(l, NULL, MAX_BYTES_DATOS);
}

int datos_generar_bytes(const LineaAnalizada *l, uint8_t *destino, int max)
{
    return procesar(l, destino, max);
}
