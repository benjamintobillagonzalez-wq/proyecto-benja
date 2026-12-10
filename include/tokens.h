/* ============================================================
 *  tokens.h  -  Estructura de datos para los tokens (entrega 3)
 *  Se parte del enum propuesto y se agregan TOKEN_ETIQUETA
 *  (palabra seguida de ':') y TOKEN_CADENA (texto entre comillas).
 * ============================================================ */
#ifndef TOKENS_H
#define TOKENS_H

#include <stddef.h>

typedef enum {
    TOKEN_MNEMONICO,
    TOKEN_REGISTRO,
    TOKEN_IDENTIFICADOR,
    TOKEN_ETIQUETA,         /* agregado: palabra seguida de ':' (_start:) */
    TOKEN_NUMERO,
    TOKEN_CADENA,           /* agregado: texto entre comillas ("Hola")    */
    TOKEN_COMA,
    TOKEN_CORCHETE_ABRE,
    TOKEN_CORCHETE_CIERRA,
    TOKEN_OPERADOR,
    TOKEN_DIRECTIVA,
    TOKEN_COMENTARIO,
    TOKEN_FIN_LINEA,
    TOKEN_DESCONOCIDO
} TipoToken;

typedef struct {
    TipoToken tipo;
    char     *lexema;        /* copia dinámica del texto del token */
    size_t    numeroLinea;   /* línea del archivo fuente           */
    size_t    columna;       /* columna donde empieza (desde 1)    */
} Token;

typedef struct {
    Token  *items;           /* arreglo dinámico, igual que ListaLineas */
    size_t  cantidad;
    size_t  capacidad;
} ListaTokens;

void        tokens_inicializar(ListaTokens *t);
int         tokens_agregar(ListaTokens *t, TipoToken tipo, const char *ini, size_t len,
                           size_t linea, size_t col);         /* 0 bien, -1 sin memoria */
void        tokens_liberar(ListaTokens *t);
const char *token_tipo_a_texto(TipoToken tipo);

#endif /* TOKENS_H */
