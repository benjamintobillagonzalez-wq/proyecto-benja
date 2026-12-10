/* ============================================================
 *  parser.h  -  M2b: análisis sintáctico (entrega 4)
 *  Recibe los tokens de UNA línea (terminados en TOKEN_FIN_LINEA),
 *  identifica etiqueta, mnemónico o directiva y operandos, y llena
 *  una LineaAnalizada. NO busca opcodes ni genera bytes.
 *  Entrega 5: acepta SHORT / NEAR antes de una etiqueta.
 * ============================================================ */
#ifndef PARSER_H
#define PARSER_H

#include "tipos.h"
#include "tokens.h"

/* Devuelve OK, ERR_SINTAXIS o ERR_INSTR_DESCONOCIDA (palabra que no es
 * mnemónico). El error ya queda reportado con su número de línea. */
CodigoError parser_analizar_instruccion(const Token *tokens, size_t cantidad,
                                        LineaAnalizada *salida);

/* Texto de un TipoOperando (para la opción -p). */
const char *parser_tipo_operando_texto(TipoOperando t);

#endif /* PARSER_H */
