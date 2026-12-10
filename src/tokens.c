/* ============================================================
 *  tokens.c  -  Lista dinámica de tokens (entrega 3)
 * ============================================================ */
#include <stdlib.h>
#include <string.h>
#include "tokens.h"

void tokens_inicializar(ListaTokens *t)
{
    t->items = NULL;
    t->cantidad = 0;
    t->capacidad = 0;
}

int tokens_agregar(ListaTokens *t, TipoToken tipo, const char *ini, size_t len,
                   size_t linea, size_t col)
{
    if (t->cantidad == t->capacidad) {
        size_t nueva = (t->capacidad == 0) ? 16 : t->capacidad * 2;
        Token *tmp = realloc(t->items, nueva * sizeof *tmp);
        if (tmp == NULL) return -1;
        t->items = tmp;
        t->capacidad = nueva;
    }
    char *lex = malloc(len + 1);
    if (lex == NULL) return -1;
    memcpy(lex, ini, len);
    lex[len] = '\0';
    Token *k = &t->items[t->cantidad++];
    k->tipo = tipo;
    k->lexema = lex;
    k->numeroLinea = linea;
    k->columna = col;
    return 0;
}

void tokens_liberar(ListaTokens *t)
{
    for (size_t i = 0; i < t->cantidad; i++) free(t->items[i].lexema);
    free(t->items);
    tokens_inicializar(t);
}

const char *token_tipo_a_texto(TipoToken tipo)
{
    switch (tipo) {
    case TOKEN_MNEMONICO:       return "MNEMONICO";
    case TOKEN_REGISTRO:        return "REGISTRO";
    case TOKEN_IDENTIFICADOR:   return "IDENTIFICADOR";
    case TOKEN_ETIQUETA:        return "ETIQUETA";
    case TOKEN_NUMERO:          return "NUMERO";
    case TOKEN_CADENA:          return "CADENA";
    case TOKEN_COMA:            return "COMA";
    case TOKEN_CORCHETE_ABRE:   return "CORCHETE_ABRE";
    case TOKEN_CORCHETE_CIERRA: return "CORCHETE_CIERRA";
    case TOKEN_OPERADOR:        return "OPERADOR";
    case TOKEN_DIRECTIVA:       return "DIRECTIVA";
    case TOKEN_COMENTARIO:      return "COMENTARIO";
    case TOKEN_FIN_LINEA:       return "FIN_LINEA";
    case TOKEN_DESCONOCIDO:     return "DESCONOCIDO";
    }
    return "?";
}
