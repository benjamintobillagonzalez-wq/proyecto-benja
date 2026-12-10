/* ============================================================
 *  salida.c  -  M9: archivo de resultados y trazas
 * ============================================================ */
#include <stdlib.h>
#include <string.h>
#include "salida.h"
#include "parser.h"
#include "errores.h"

/* ---------- utilidades de formato (columnas con texto UTF-8) ---------- */

static int ancho_utf8(const char *s)
{
    int n = 0;
    for (; *s; s++) if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

static void columna(FILE *f, const char *s, int ancho)
{
    fputs(s, f);
    for (int k = ancho_utf8(s); k < ancho; k++) fputc(' ', f);
}

static void linea_sep(FILE *f, int n, char c)
{
    for (int k = 0; k < n; k++) fputc(c, f);
    fputc('\n', f);
}

static void bytes_hex(char *destino, size_t max, const uint8_t *b, int n)
{
    size_t k = 0;
    destino[0] = '\0';
    for (int i = 0; i < n && k + 4 < max; i++)
        k += (size_t)snprintf(destino + k, max - k, i ? " %02X" : "%02X", b[i]);
}

static const char *texto_seccion(Seccion s)
{
    return s == SEC_DATA ? ".data" : s == SEC_TEXT ? ".text" : "-";
}

/* ---------- archivo de salida ---------- */

CodigoError salida_abrir(FILE **f, const char *ruta)
{
    *f = fopen(ruta, "w");
    if (*f == NULL) {
        errores_reportar_detalle(ERR_ARCHIVO, 0, ruta);
        return ERR_ARCHIVO;
    }
    return OK;
}

static int comparar_por_linea(const void *a, const void *b)
{
    const Simbolo *x = *(const Simbolo *const *)a, *y = *(const Simbolo *const *)b;
    size_t lx = x->definida ? x->linea : (size_t)-1;
    size_t ly = y->definida ? y->linea : (size_t)-1;
    return (lx > ly) - (lx < ly);
}

void salida_escribir_simbolos(FILE *f, const TablaSimbolos *t)
{
    int n = t->orden.cantidad;
    int ancho = 20;
    const Simbolo **v = malloc((size_t)(n > 0 ? n : 1) * sizeof *v);
    if (v == NULL) return;
    int i = 0;
    for (const NodoLista *k = t->orden.primero; k != NULL; k = k->siguiente) {
        v[i] = k->dato;
        if (ancho_utf8(v[i]->nombre) + 2 > ancho) ancho = ancho_utf8(v[i]->nombre) + 2;
        i++;
    }
    qsort(v, (size_t)n, sizeof *v, comparar_por_linea);    /* orden de definición */

    fprintf(f, "1. TABLA DE SÍMBOLOS\n");
    linea_sep(f, ancho + 46, '-');
    columna(f, "Etiqueta", ancho); columna(f, "Dirección", 14); columna(f, "Sección", 10);
    columna(f, "Estado", 14); fputs("Usada\n", f);
    linea_sep(f, ancho + 46, '-');
    if (n == 0) fprintf(f, "(sin etiquetas)\n");
    for (i = 0; i < n; i++) {
        char dir[16];
        snprintf(dir, sizeof dir, "0x%08X", v[i]->direccion);
        columna(f, v[i]->nombre, ancho);
        columna(f, v[i]->definida ? dir : "-", 14);
        columna(f, texto_seccion(v[i]->seccion), 10);
        columna(f, v[i]->definida ? "Definida" : "No definida", 14);
        fputs(v[i]->usada ? "Sí\n" : "No\n", f);
    }
    fputc('\n', f);
    free(v);
}

void salida_escribir_datos(FILE *f, const ResultadoEnsamblado *res)
{
    int ancho = 26;
    for (const NodoLista *k = res->datos.primero; k != NULL; k = k->siguiente) {
        const DatoEnsamblado *d = k->dato;
        if (ancho_utf8(d->texto) + 2 > ancho) ancho = ancho_utf8(d->texto) + 2;
    }
    fprintf(f, "2. SECCIÓN DE DATOS (.data)   base 0x%08X\n", DIR_BASE_DATA);
    linea_sep(f, ancho + 40, '-');
    columna(f, "Dirección", 14); columna(f, "Contenido", ancho); fputs("Hexadecimal\n", f);
    linea_sep(f, ancho + 40, '-');
    if (res->datos.cantidad == 0) fprintf(f, "(sin datos)\n");
    for (const NodoLista *k = res->datos.primero; k != NULL; k = k->siguiente) {
        const DatoEnsamblado *d = k->dato;
        char dir[16], hex[MAX_BYTES_DATOS * 3 + 1];
        snprintf(dir, sizeof dir, "0x%08X", d->direccion);
        bytes_hex(hex, sizeof hex, d->bytes, d->tam);
        columna(f, dir, 14); columna(f, d->texto, ancho); fprintf(f, "%s\n", hex);
    }
    fputc('\n', f);
}

void salida_escribir_codigo(FILE *f, const ResultadoEnsamblado *res)
{
    int ancho = 22;
    for (const NodoLista *k = res->codigo.primero; k != NULL; k = k->siguiente) {
        const InstruccionEnsamblada *i = k->dato;
        if (i->tam * 3 + 2 > ancho) ancho = i->tam * 3 + 2;
    }
    fprintf(f, "3. SECCIÓN DE CÓDIGO (.text)   base 0x%08X\n", DIR_BASE_TEXT);
    linea_sep(f, ancho + 44, '-');
    columna(f, "Dirección", 14); columna(f, "Código máquina", ancho); fputs("Instrucción\n", f);
    linea_sep(f, ancho + 44, '-');
    if (res->codigo.cantidad == 0) fprintf(f, "(sin instrucciones)\n");
    for (const NodoLista *k = res->codigo.primero; k != NULL; k = k->siguiente) {
        const InstruccionEnsamblada *i = k->dato;
        char dir[16], hex[MAX_BYTES_INSTR * 3 + 1];
        snprintf(dir, sizeof dir, "0x%08X", i->direccion);
        bytes_hex(hex, sizeof hex, i->bytes, i->tam);
        columna(f, dir, 14); columna(f, hex, ancho); fprintf(f, "%s\n", i->texto);
    }
    fputc('\n', f);
}

/* 16 bytes por renglón, con la dirección del primero. */
static void volcar(FILE *f, const char *nombre, uint32_t base, const Lista *l, int es_codigo)
{
    int en_renglon = 0, total = 0;
    uint32_t dir = base;
    fprintf(f, "%s:\n", nombre);
    for (const NodoLista *k = l->primero; k != NULL; k = k->siguiente) {
        const uint8_t *b = es_codigo ? ((const InstruccionEnsamblada *)k->dato)->bytes
                                     : ((const DatoEnsamblado *)k->dato)->bytes;
        int n = es_codigo ? ((const InstruccionEnsamblada *)k->dato)->tam
                          : ((const DatoEnsamblado *)k->dato)->tam;
        for (int i = 0; i < n; i++) {
            if (en_renglon == 0) fprintf(f, "  0x%08X:", dir);
            fprintf(f, " %02X", b[i]);
            dir++; total++;
            if (++en_renglon == 16) { fputc('\n', f); en_renglon = 0; }
        }
    }
    if (en_renglon != 0) fputc('\n', f);
    if (total == 0) fprintf(f, "  (vacío)\n");
    fprintf(f, "  Total: %d bytes\n\n", total);
}

void salida_escribir_hex_continuo(FILE *f, const ResultadoEnsamblado *res)
{
    fprintf(f, "4. CÓDIGO MÁQUINA (hexadecimal continuo)\n");
    linea_sep(f, 66, '-');
    volcar(f, ".text", DIR_BASE_TEXT, &res->codigo, 1);
    volcar(f, ".data", DIR_BASE_DATA, &res->datos, 0);
}

CodigoError salida_generar(const char *ruta, const char *fuente,
                           const TablaSimbolos *t, const ResultadoEnsamblado *res)
{
    FILE *f;
    CodigoError rc = salida_abrir(&f, ruta);
    if (rc != OK) return rc;
    linea_sep(f, 66, '=');
    fprintf(f, " ENSAMBLADOR IA-32 (32 bits, sintaxis NASM)\n");
    fprintf(f, " Archivo fuente: %s\n", fuente);
    fprintf(f, " Base .text: 0x%08X     Base .data: 0x%08X\n", DIR_BASE_TEXT, DIR_BASE_DATA);
    linea_sep(f, 66, '=');
    fputc('\n', f);
    salida_escribir_simbolos(f, t);
    salida_escribir_datos(f, res);
    salida_escribir_codigo(f, res);
    salida_escribir_hex_continuo(f, res);
    if (fclose(f) != 0) {
        errores_reportar_detalle(ERR_ARCHIVO, 0, ruta);
        return ERR_ARCHIVO;
    }
    return OK;
}

/* ---------- impresión en consola y trazas ---------- */

void salida_imprimir_hex(FILE *f, const InstruccionEnsamblada *i)
{
    for (int k = 0; k < i->tam; k++) fprintf(f, k ? " %02X" : "%02X", i->bytes[k]);
    fputc('\n', f);
}

void salida_imprimir_tokens(FILE *f, const ListaTokens *t)
{
    for (size_t k = 0; k < t->cantidad; k++) {
        const Token *x = &t->items[k];
        fprintf(f, "%4lu | %3lu | %-16s | %s\n", (unsigned long)x->numeroLinea, (unsigned long)x->columna,
                token_tipo_a_texto(x->tipo), x->lexema);
    }
}

static void imprimir_operando(FILE *f, const Operando *o)
{
    switch (o->tipo) {
    case OP_REG8: case OP_REG32:
        fprintf(f, "%s(reg=%d, %d bits)", parser_tipo_operando_texto(o->tipo), o->reg, o->tamano); break;
    case OP_IMM:
        fprintf(f, "IMM(valor=%u, 0x%X)", o->valor, o->valor); break;
    case OP_MEM_REG:
        fprintf(f, "MEM(base=%d, desp=%d)", o->reg, (int32_t)o->valor); break;
    case OP_ETIQUETA:
        fprintf(f, "ETIQUETA(%s, %d bits)", o->etiqueta, o->tamano); break;
    case OP_NINGUNO:
        fprintf(f, "-"); break;
    }
}

void salida_imprimir_linea(FILE *f, const LineaAnalizada *l)
{
    static const char *const TIPOS[] = { "VACIA", "DIRECTIVA", "DATO", "INSTRUCCION" };
    fprintf(f, "Línea %d: %s", l->num_linea, TIPOS[l->tipo]);
    if (l->tiene_etiqueta) fprintf(f, "  etiqueta=%s", l->etiqueta);
    if (l->tipo != LIN_VACIA) fprintf(f, "  mnemonico=%s", l->mnemonico);
    if (l->tipo == LIN_INSTRUCCION) {
        fprintf(f, "  operandos=%d", l->num_ops);
        for (int k = 0; k < l->num_ops; k++) { fputs(k ? ", " : "  [", f); imprimir_operando(f, &l->ops[k]); }
        if (l->num_ops) fputc(']', f);
    } else if (l->texto_operandos[0]) {
        fprintf(f, "  valores=%s", l->texto_operandos);
    }
    fputc('\n', f);
}

void salida_imprimir_referencias(FILE *f, const TablaReferencias *t, const char *titulo)
{
    static const char *const TIPOS[] = { "REF_REL8", "REF_REL32", "REF_ABS32" };
    fprintf(f, "\nTabla de referencias pendientes (%s)\n", titulo);
    linea_sep(f, 104, '-');
    columna(f, "Etiqueta", 17); columna(f, "Instrucción", 13); columna(f, "Pos.", 6);
    columna(f, "Índice", 8); columna(f, "Dir. sig.", 13); columna(f, "Tam.", 7);
    columna(f, "Tipo", 11); columna(f, "Línea", 7); columna(f, "Estado", 11); fputs("Bytes\n", f);
    linea_sep(f, 104, '-');
    if (t->entradas.cantidad == 0) fprintf(f, "(vacía)\n");
    for (const NodoLista *k = t->entradas.primero; k != NULL; k = k->siguiente) {
        const ReferenciaPendiente *r = k->dato;
        char hex[MAX_BYTES_INSTR * 3 + 1];
        bytes_hex(hex, sizeof hex, r->instruccion->bytes, r->instruccion->tam);
        fprintf(f, "%-16s 0x%08X   %-5u %-7u 0x%08X   %-6u %-10s %-6lu %-10s %s\n",
                r->nombreEtiqueta, r->instruccion->direccion, r->posicionDesplazamiento,
                (unsigned)(r->instruccion->direccion - DIR_BASE_TEXT) + r->posicionDesplazamiento,
                r->direccionSiguienteInstruccion, r->tamanoDesplazamiento, TIPOS[r->tipo],
                (unsigned long)r->numeroLinea, r->resuelta ? "Resuelta" : "Pendiente", hex);
    }
}
