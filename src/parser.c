/* ============================================================
 *  parser.c  -  M2b: análisis sintáctico (entrega 4)
 *
 *  Gramática de una línea:
 *    linea       := [ ETIQUETA ] [ instruccion | directiva ] [ COMENTARIO ] FIN_LINEA
 *    instruccion := MNEMONICO [ operando { COMA operando } ]
 *    operando    := REGISTRO | NUMERO | [-]NUMERO | [SHORT|NEAR] IDENTIFICADOR
 *                 | CORCHETE_ABRE REGISTRO [ OPERADOR NUMERO ] CORCHETE_CIERRA
 *    directiva   := DIRECTIVA ...   |   CORCHETE_ABRE DIRECTIVA ... CORCHETE_CIERRA
 *
 *  La instrucción se reconoce con una máquina de estados:
 *    INICIO -> DESPUES_MNEM -> DESPUES_OPERANDO <-> ESPERA_OPERANDO -> FIN
 * ============================================================ */
#include <stdio.h>
#include <string.h>
#include "parser.h"
#include "analizador.h"
#include "lexico.h"
#include "errores.h"

typedef enum { E_INICIO, E_DESPUES_MNEM, E_DESPUES_OPERANDO, E_ESPERA_OPERANDO, E_FIN } Estado;

static const char *const DIRECTIVAS_DATO[] = { "DB", "DW", "DD", "RESB", "RESW", "RESD" };

/* Token k, o el último (FIN_LINEA) si k se sale del arreglo: validación de límites. */
static const Token *tok(const Token *tk, size_t cantidad, size_t k)
{
    return (k < cantidad) ? &tk[k] : &tk[cantidad - 1];
}

static int es_fin(const Token *t)
{
    return t->tipo == TOKEN_FIN_LINEA || t->tipo == TOKEN_COMENTARIO;
}

static int es_directiva_dato(const char *lexema)
{
    return esta_en_tabla(lexema, DIRECTIVAS_DATO, sizeof DIRECTIVAS_DATO / sizeof DIRECTIVAS_DATO[0]);
}

static CodigoError error_sintaxis(int linea, const char *msg, const char *lexema)
{
    char detalle[256];
    if (lexema != NULL && lexema[0] != '\0') snprintf(detalle, sizeof detalle, "%s '%s'", msg, lexema);
    else                                     snprintf(detalle, sizeof detalle, "%s", msg);
    errores_reportar_detalle(ERR_SINTAXIS, linea, detalle);
    return ERR_SINTAXIS;
}

static void copiar(char *destino, const char *origen, size_t max)
{
    strncpy(destino, origen, max - 1);
    destino[max - 1] = '\0';
}

/* Reconstruye el texto de los tokens [desde, hasta) con espaciado normal:
 * "mov esi, msg", "mov eax, [ebx + 4]", "\"Hola\", 0". */
static void unir_tokens(const Token *tk, size_t desde, size_t hasta, char *destino, size_t max)
{
    size_t n = 0;
    int espacio = 0, en_corchete = 0;
    destino[0] = '\0';
#define PONER(str) do { const char *p_ = (str); while (*p_ && n + 1 < max) destino[n++] = *p_++; destino[n] = '\0'; } while (0)
    for (size_t k = desde; k < hasta; k++) {
        const Token *t = &tk[k];
        switch (t->tipo) {
        case TOKEN_COMA:            PONER(","); espacio = 1; break;
        case TOKEN_CORCHETE_CIERRA: PONER("]"); espacio = 1; en_corchete = 0; break;
        case TOKEN_CORCHETE_ABRE:   if (espacio) PONER(" "); PONER("["); espacio = 0; en_corchete = 1; break;
        case TOKEN_OPERADOR:
            if (en_corchete) { PONER(" "); PONER(t->lexema); espacio = 1; }
            else             { if (espacio) PONER(" "); PONER(t->lexema); espacio = 0; }
            break;
        default:
            if (espacio) PONER(" ");
            PONER(t->lexema);
            espacio = 1;
        }
    }
#undef PONER
}

static size_t indice_fin(const Token *tk, size_t cantidad, size_t desde)
{
    size_t k = desde;
    while (k < cantidad && !es_fin(&tk[k])) k++;
    return k;
}

/* Convierte un NUMERO (con signo opcional) a uint32_t en complemento a dos. */
static CodigoError convertir_numero(const Token *t, int negativo, uint32_t *valor, int linea)
{
    uint32_t v;
    if (!analizador_texto_a_numero(t->lexema, &v)) {
        errores_reportar_detalle(ERR_VALOR_FUERA_RANGO, linea, t->lexema);
        return ERR_VALOR_FUERA_RANGO;
    }
    if (negativo) {
        if (v > 0x80000000u) {
            errores_reportar_detalle(ERR_VALOR_FUERA_RANGO, linea, t->lexema);
            return ERR_VALOR_FUERA_RANGO;
        }
        v = (uint32_t)(-(int64_t)v);
    }
    *valor = v;
    return OK;
}

/* Lee un operando a partir de tokens[*i] y avanza *i. */
static CodigoError leer_operando(const Token *tk, size_t cantidad, size_t *i, Operando *op, int linea)
{
    const Token *t = tok(tk, cantidad, *i);
    memset(op, 0, sizeof *op);

    switch (t->tipo) {
    case TOKEN_REGISTRO: {
        int es8;
        op->reg = analizador_codigo_registro(t->lexema, &es8);
        op->tipo = es8 ? OP_REG8 : OP_REG32;
        op->tamano = es8 ? 8 : 32;
        *i += 1;
        return OK;
    }
    case TOKEN_OPERADOR:                       /* inmediato con signo: -5, +5 */
        if ((t->lexema[0] == '-' || t->lexema[0] == '+') &&
            tok(tk, cantidad, *i + 1)->tipo == TOKEN_NUMERO) {
            op->tipo = OP_IMM;
            op->tamano = 32;
            CodigoError rc = convertir_numero(tok(tk, cantidad, *i + 1), t->lexema[0] == '-', &op->valor, linea);
            *i += 2;
            return rc;
        }
        return error_sintaxis(linea, "operando inválido", t->lexema);
    case TOKEN_NUMERO: {
        op->tipo = OP_IMM;
        op->tamano = 32;
        *i += 1;
        return convertir_numero(t, 0, &op->valor, linea);
    }
    case TOKEN_IDENTIFICADOR: {
        static const char *const DISTANCIA[] = { "SHORT", "NEAR" };
        if (esta_en_tabla(t->lexema, DISTANCIA, 2)) {          /* entrega 5 */
            const Token *e = tok(tk, cantidad, *i + 1);
            if (e->tipo != TOKEN_IDENTIFICADOR)
                return error_sintaxis(linea, "se esperaba una etiqueta después de", t->lexema);
            op->tipo = OP_ETIQUETA;
            op->tamano = esta_en_tabla(t->lexema, DISTANCIA, 1) ? 8 : 32;   /* SHORT = 8 */
            copiar(op->etiqueta, e->lexema, MAX_ID);
            *i += 2;
            return OK;
        }
        op->tipo = OP_ETIQUETA;
        op->tamano = 32;                                       /* por defecto rel32 / abs32 */
        copiar(op->etiqueta, t->lexema, MAX_ID);
        *i += 1;
        return OK;
    }
    case TOKEN_CORCHETE_ABRE: {
        const Token *r = tok(tk, cantidad, *i + 1);
        int es8 = 0;
        if (r->tipo != TOKEN_REGISTRO)
            return error_sintaxis(linea, "se esperaba un registro dentro de [ ]", NULL);
        int codigo = analizador_codigo_registro(r->lexema, &es8);
        if (es8)
            return error_sintaxis(linea, "la dirección debe usar un registro de 32 bits:", r->lexema);
        op->tipo = OP_MEM_REG;
        op->tamano = 0;
        op->reg = codigo;
        const Token *s = tok(tk, cantidad, *i + 2);
        if (s->tipo == TOKEN_OPERADOR && (s->lexema[0] == '+' || s->lexema[0] == '-')) {
            const Token *num = tok(tk, cantidad, *i + 3);
            if (num->tipo != TOKEN_NUMERO)
                return error_sintaxis(linea, "se esperaba un número después de", s->lexema);
            CodigoError rc = convertir_numero(num, s->lexema[0] == '-', &op->valor, linea);
            if (rc != OK) return rc;
            if (tok(tk, cantidad, *i + 4)->tipo != TOKEN_CORCHETE_CIERRA)
                return error_sintaxis(linea, "se esperaba ']'", NULL);
            *i += 5;
            return OK;
        }
        if (s->tipo != TOKEN_CORCHETE_CIERRA)
            return error_sintaxis(linea, "se esperaba ']'", NULL);
        *i += 3;
        return OK;
    }
    case TOKEN_DESCONOCIDO:
        return error_sintaxis(linea, "carácter o número no reconocido", t->lexema);
    case TOKEN_FIN_LINEA:
    case TOKEN_COMENTARIO:
        return error_sintaxis(linea, "falta un operando", NULL);
    default:
        return error_sintaxis(linea, "operando inválido", t->lexema);
    }
}

/* Analiza una directiva cuyo nombre está en tokens[i].
 * en_corchetes: forma [BITS 32]. */
static CodigoError leer_directiva(const Token *tk, size_t cantidad, size_t i,
                                  LineaAnalizada *s, int en_corchetes)
{
    int linea = s->num_linea;
    const Token *d = tok(tk, cantidad, i);
    analizador_mayusculas(s->mnemonico, d->lexema, MAX_ID);
    size_t k = i + 1;

    if (es_directiva_dato(d->lexema)) {                       /* db, dw, dd, res* */
        if (en_corchetes) return error_sintaxis(linea, "definición de datos entre corchetes", NULL);
        s->tipo = LIN_DATO;
        size_t fin = indice_fin(tk, cantidad, k);
        int es_res = (s->mnemonico[0] == 'R');
        int items = 0;
        while (k < fin) {
            const Token *t = &tk[k];
            if (t->tipo == TOKEN_CADENA && !es_res) {
                k++;
            } else if (t->tipo == TOKEN_NUMERO) {
                k++;
            } else if (t->tipo == TOKEN_OPERADOR && t->lexema[0] == '-' && !es_res &&
                       tok(tk, cantidad, k + 1)->tipo == TOKEN_NUMERO) {
                k += 2;
            } else {
                return error_sintaxis(linea, "valor inválido en la definición de datos", t->lexema);
            }
            items++;
            if (k < fin) {
                if (tk[k].tipo != TOKEN_COMA)
                    return error_sintaxis(linea, "falta coma entre valores", tk[k].lexema);
                k++;
                if (k >= fin) return error_sintaxis(linea, "falta un valor después de la coma", NULL);
            }
        }
        if (items == 0) return error_sintaxis(linea, "la directiva necesita al menos un valor:", s->mnemonico);
        if (es_res && items != 1) return error_sintaxis(linea, "la directiva lleva un solo número:", s->mnemonico);
        unir_tokens(tk, i + 1, fin, s->texto_operandos, MAX_LINEA);
        return OK;
    }

    s->tipo = LIN_DIRECTIVA;
    if (strcmp(s->mnemonico, "BITS") == 0) {
        const Token *n = tok(tk, cantidad, k);
        if (n->tipo != TOKEN_NUMERO) return error_sintaxis(linea, "BITS necesita un número", NULL);
        if (convertir_numero(n, 0, &s->ops[0].valor, linea) != OK) return ERR_SINTAXIS;
        s->ops[0].tipo = OP_IMM;
        s->num_ops = 1;
        k++;
    } else {                                                  /* SECTION, GLOBAL */
        const Token *n = tok(tk, cantidad, k);
        if (n->tipo != TOKEN_IDENTIFICADOR)
            return error_sintaxis(linea, "se esperaba un nombre después de", s->mnemonico);
        size_t desde = k;
        k++;
        if (strcmp(s->mnemonico, "GLOBAL") == 0) {            /* global a, b, c */
            while (tok(tk, cantidad, k)->tipo == TOKEN_COMA) {
                if (tok(tk, cantidad, k + 1)->tipo != TOKEN_IDENTIFICADOR)
                    return error_sintaxis(linea, "se esperaba un nombre después de ','", NULL);
                k += 2;
            }
        }
        copiar(s->ops[0].etiqueta, n->lexema, MAX_ID);
        s->ops[0].tipo = OP_ETIQUETA;
        s->num_ops = 1;
        unir_tokens(tk, desde, k, s->texto_operandos, MAX_LINEA);
    }
    if (en_corchetes) {
        if (tok(tk, cantidad, k)->tipo != TOKEN_CORCHETE_CIERRA)
            return error_sintaxis(linea, "se esperaba ']'", NULL);
        k++;
    }
    if (!es_fin(tok(tk, cantidad, k)))
        return error_sintaxis(linea, "texto sobrante después de la directiva", tok(tk, cantidad, k)->lexema);
    return OK;
}

CodigoError parser_analizar_instruccion(const Token *tk, size_t cantidad, LineaAnalizada *s)
{
    memset(s, 0, sizeof *s);
    s->tipo = LIN_VACIA;
    if (cantidad == 0) return OK;
    int linea = (int)tk[0].numeroLinea;
    s->num_linea = linea;

    Estado estado = E_INICIO;
    size_t i = 0, inicio_instr = 0;
    int etiqueta_vista = 0;

    while (estado != E_FIN) {
        const Token *t = tok(tk, cantidad, i);
        switch (estado) {
        case E_INICIO:
            if (t->tipo == TOKEN_ETIQUETA) {
                if (etiqueta_vista) return error_sintaxis(linea, "dos etiquetas en la misma línea", t->lexema);
                copiar(s->etiqueta, t->lexema, MAX_ID);
                s->tiene_etiqueta = 1;
                etiqueta_vista = 1;
                i++;
            } else if (t->tipo == TOKEN_IDENTIFICADOR && !etiqueta_vista &&
                       tok(tk, cantidad, i + 1)->tipo == TOKEN_DIRECTIVA &&
                       es_directiva_dato(tok(tk, cantidad, i + 1)->lexema)) {
                copiar(s->etiqueta, t->lexema, MAX_ID);      /* msg db "Hola", 0 */
                s->tiene_etiqueta = 1;
                etiqueta_vista = 1;
                i++;
            } else if (t->tipo == TOKEN_MNEMONICO) {
                analizador_mayusculas(s->mnemonico, t->lexema, MAX_ID);
                s->tipo = LIN_INSTRUCCION;
                inicio_instr = i;
                i++;
                estado = E_DESPUES_MNEM;
            } else if (t->tipo == TOKEN_DIRECTIVA) {
                return leer_directiva(tk, cantidad, i, s, 0);
            } else if (t->tipo == TOKEN_CORCHETE_ABRE && tok(tk, cantidad, i + 1)->tipo == TOKEN_DIRECTIVA) {
                return leer_directiva(tk, cantidad, i + 1, s, 1);
            } else if (es_fin(t)) {
                estado = E_FIN;
            } else if (t->tipo == TOKEN_IDENTIFICADOR) {
                errores_reportar_detalle(ERR_INSTR_DESCONOCIDA, linea, t->lexema);
                return ERR_INSTR_DESCONOCIDA;
            } else if (t->tipo == TOKEN_DESCONOCIDO) {
                return error_sintaxis(linea, "carácter o número no reconocido", t->lexema);
            } else {
                return error_sintaxis(linea, "se esperaba un mnemónico", t->lexema);
            }
            break;

        case E_DESPUES_MNEM:
            if (es_fin(t)) {
                estado = E_FIN;
            } else if (t->tipo == TOKEN_COMA) {
                return error_sintaxis(linea, "operando inválido", t->lexema);
            } else {
                CodigoError rc = leer_operando(tk, cantidad, &i, &s->ops[0], linea);
                if (rc != OK) return rc;
                s->num_ops = 1;
                estado = E_DESPUES_OPERANDO;
            }
            break;

        case E_DESPUES_OPERANDO:
            if (t->tipo == TOKEN_COMA) {
                if (s->num_ops == MAX_OPERANDOS) return error_sintaxis(linea, "demasiados operandos", NULL);
                i++;
                estado = E_ESPERA_OPERANDO;
            } else if (es_fin(t)) {
                estado = E_FIN;
            } else {
                return error_sintaxis(linea, "falta coma entre operandos antes de", t->lexema);
            }
            break;

        case E_ESPERA_OPERANDO:
            if (es_fin(t)) return error_sintaxis(linea, "falta el segundo operando", NULL);
            {
                CodigoError rc = leer_operando(tk, cantidad, &i, &s->ops[s->num_ops], linea);
                if (rc != OK) return rc;
                s->num_ops++;
                estado = E_DESPUES_OPERANDO;
            }
            break;

        case E_FIN:
            break;
        }
    }

    if (s->tipo == LIN_INSTRUCCION)
        unir_tokens(tk, inicio_instr, indice_fin(tk, cantidad, inicio_instr), s->texto_original, MAX_LINEA);
    return OK;
}

const char *parser_tipo_operando_texto(TipoOperando t)
{
    switch (t) {
    case OP_NINGUNO:  return "-";
    case OP_REG8:     return "REG8";
    case OP_REG32:    return "REG32";
    case OP_IMM:      return "IMM";
    case OP_MEM_REG:  return "MEM";
    case OP_ETIQUETA: return "ETIQUETA";
    }
    return "?";
}
