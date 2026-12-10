/* ============================================================
 *  lexico.c  -  M2a: analizador léxico (entrega 3)
 *  Recorre la línea carácter por carácter con una tabla de decisión.
 *  Cualquier carácter no reconocido produce TOKEN_DESCONOCIDO, así
 *  el ciclo siempre avanza.
 * ============================================================ */
#include <ctype.h>
#include <string.h>
#include "lexico.h"

#define MAX_TOKEN_NUM 128

/* ---- Tablas de palabras (comparación sin mayúsculas) ---- */
static const char *const MNEMONICOS[] = {
    "MOV", "ADD", "SUB", "CMP", "JMP",                 /* pedidos en la etapa 3   */
    "INC", "DEC", "XOR", "AND", "OR", "PUSH", "POP",   /* programa de ejemplo     */
    "JE", "JNE", "INT",
    "JG", "JL", "JGE", "JLE",                          /* saltos de la etapa 5    */
    "NOP"
};
static const char *const REGISTROS[] = {
    "EAX", "ECX", "EDX", "EBX", "ESP", "EBP", "ESI", "EDI",
    "AL", "CL", "DL", "BL", "AH", "CH", "DH", "BH"
};
static const char *const DIRECTIVAS[] = {
    "BITS", "SECTION", "GLOBAL", "DB", "DW", "DD", "RESB", "RESW", "RESD"
};
#define N(t) (sizeof(t) / sizeof((t)[0]))

int esta_en_tabla(const char *palabra, const char *const tabla[], size_t n)
{
    for (size_t i = 0; i < n; i++) {
        const char *a = palabra, *b = tabla[i];
        while (*a && *b && toupper((unsigned char)*a) == toupper((unsigned char)*b)) { a++; b++; }
        if (*a == '\0' && *b == '\0') return 1;
    }
    return 0;
}

static int es_hex(const char *s, size_t n)
{
    if (n == 0) return 0;
    for (size_t i = 0; i < n; i++) if (!isxdigit((unsigned char)s[i])) return 0;
    return 1;
}

int es_numero_valido(const char *texto)
{
    size_t n = strlen(texto);
    if (n == 0) return 0;
    if (n >= 2 && texto[0] == '0' && (texto[1] == 'x' || texto[1] == 'X'))
        return es_hex(texto + 2, n - 2);
    if (texto[n - 1] == 'h' || texto[n - 1] == 'H')
        return es_hex(texto, n - 1);
    for (size_t i = 0; i < n; i++) if (!isdigit((unsigned char)texto[i])) return 0;
    return 1;
}

static int es_inicio_palabra(char c) { return isalpha((unsigned char)c) || c == '_' || c == '.' || c == '$'; }
static int es_parte_palabra(char c)  { return isalnum((unsigned char)c) || c == '_' || c == '.' || c == '$'; }

int lexico_analizar_linea(const Linea *l, ListaTokens *t)
{
    const char *s = l->texto;
    size_t len = strlen(s);
    size_t i = 0, nl = l->numero;

#define AGREGAR(tipo, ini, n, col) do { if (tokens_agregar(t, (tipo), (ini), (n), nl, (col)) != 0) return -1; } while (0)

    while (i < len) {
        char c = s[i];
        size_t col = i + 1;

        if (c == ' ' || c == '\t') {                         /* espacio: saltar      */
            i++;
        } else if (c == ';') {                               /* comentario completo  */
            AGREGAR(TOKEN_COMENTARIO, s + i, len - i, col);
            i = len;
        } else if (c == ',') {
            AGREGAR(TOKEN_COMA, s + i, 1, col); i++;
        } else if (c == '[') {
            AGREGAR(TOKEN_CORCHETE_ABRE, s + i, 1, col); i++;
        } else if (c == ']') {
            AGREGAR(TOKEN_CORCHETE_CIERRA, s + i, 1, col); i++;
        } else if (c == '+' || c == '-' || c == '*') {
            AGREGAR(TOKEN_OPERADOR, s + i, 1, col); i++;
        } else if (c == '"' || c == '\'') {                  /* cadena               */
            size_t j = i + 1;
            while (j < len && s[j] != c) j++;
            if (j < len) { AGREGAR(TOKEN_CADENA, s + i, j - i + 1, col); i = j + 1; }
            else         { AGREGAR(TOKEN_DESCONOCIDO, s + i, len - i, col); i = len; }
        } else if (isdigit((unsigned char)c)) {              /* número               */
            size_t j = i;
            while (j < len && (isalnum((unsigned char)s[j]) || s[j] == '_')) j++;
            char buf[MAX_TOKEN_NUM];
            size_t n = j - i < sizeof buf - 1 ? j - i : sizeof buf - 1;
            memcpy(buf, s + i, n); buf[n] = '\0';
            AGREGAR(es_numero_valido(buf) ? TOKEN_NUMERO : TOKEN_DESCONOCIDO, s + i, j - i, col);
            i = j;
        } else if (es_inicio_palabra(c)) {                   /* palabra              */
            size_t j = i + 1;
            while (j < len && es_parte_palabra(s[j])) j++;
            char palabra[256];
            size_t n = j - i < sizeof palabra - 1 ? j - i : sizeof palabra - 1;
            memcpy(palabra, s + i, n); palabra[n] = '\0';

            if (esta_en_tabla(palabra, MNEMONICOS, N(MNEMONICOS))) {
                AGREGAR(TOKEN_MNEMONICO, s + i, j - i, col);
            } else if (esta_en_tabla(palabra, REGISTROS, N(REGISTROS))) {
                AGREGAR(TOKEN_REGISTRO, s + i, j - i, col);
            } else if (esta_en_tabla(palabra, DIRECTIVAS, N(DIRECTIVAS))) {
                AGREGAR(TOKEN_DIRECTIVA, s + i, j - i, col);
            } else {
                size_t k = j;
                while (k < len && (s[k] == ' ' || s[k] == '\t')) k++;
                if (k < len && s[k] == ':') {                /* etiqueta: se consume ':' */
                    AGREGAR(TOKEN_ETIQUETA, s + i, j - i, col);
                    j = k + 1;
                } else {
                    AGREGAR(TOKEN_IDENTIFICADOR, s + i, j - i, col);
                }
            }
            i = j;
        } else {                                             /* no reconocido        */
            AGREGAR(TOKEN_DESCONOCIDO, s + i, 1, col); i++;
        }
    }
    AGREGAR(TOKEN_FIN_LINEA, "", 0, len + 1);
#undef AGREGAR
    return 0;
}

int lexico_analizar_todo(const ListaLineas *ls, ListaTokens *t)
{
    for (size_t i = 0; i < ls->cantidad; i++)
        if (lexico_analizar_linea(&ls->items[i], t) != 0) return -1;
    return 0;
}
