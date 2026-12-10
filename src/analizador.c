/* ============================================================
 *  analizador.c  -  M2: utilidades de números y registros
 * ============================================================ */
#include <ctype.h>
#include <string.h>
#include "analizador.h"

int analizador_texto_a_numero(const char *texto, uint32_t *valor)
{
    size_t n = strlen(texto);
    int base = 10;
    const char *ini = texto;
    size_t len = n;

    if (n >= 2 && texto[0] == '0' && (texto[1] == 'x' || texto[1] == 'X')) {
        base = 16; ini = texto + 2; len = n - 2;
    } else if (n >= 1 && (texto[n - 1] == 'h' || texto[n - 1] == 'H')) {
        base = 16; len = n - 1;
    }
    if (len == 0) return 0;

    uint64_t acc = 0;
    for (size_t i = 0; i < len; i++) {
        int c = (unsigned char)ini[i], d;
        if (isdigit(c))                       d = c - '0';
        else if (base == 16 && isxdigit(c))   d = toupper(c) - 'A' + 10;
        else                                  return 0;
        acc = acc * (uint64_t)base + (uint64_t)d;
        if (acc > 0xFFFFFFFFull) return 0;    /* no cabe en 32 bits */
    }
    *valor = (uint32_t)acc;
    return 1;
}

int analizador_codigo_registro(const char *nombre, int *es_8bits)
{
    static const char *const R32[] = { "EAX", "ECX", "EDX", "EBX", "ESP", "EBP", "ESI", "EDI" };
    static const char *const R8[]  = { "AL",  "CL",  "DL",  "BL",  "AH",  "CH",  "DH",  "BH"  };
    char m[8];
    analizador_mayusculas(m, nombre, sizeof m);
    for (int i = 0; i < 8; i++) {
        if (strcmp(m, R32[i]) == 0) { if (es_8bits) *es_8bits = 0; return i; }
        if (strcmp(m, R8[i]) == 0)  { if (es_8bits) *es_8bits = 1; return i; }
    }
    return -1;
}

void analizador_mayusculas(char *destino, const char *origen, size_t max)
{
    size_t i = 0;
    for (; origen[i] != '\0' && i + 1 < max; i++)
        destino[i] = (char)toupper((unsigned char)origen[i]);
    destino[i] = '\0';
}
