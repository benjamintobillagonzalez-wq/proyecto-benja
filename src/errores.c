/* ============================================================
 *  errores.c  -  M10: manejo de errores y advertencias
 * ============================================================ */
#include <stdio.h>
#include "errores.h"

static int total_errores = 0;
static int total_advertencias = 0;

const char *errores_descripcion(CodigoError codigo)
{
    switch (codigo) {
    case OK:                           return "sin error";
    case ERR_ARCHIVO:                  return "no se pudo abrir o escribir el archivo";
    case ERR_SINTAXIS:                 return "error de sintaxis";
    case ERR_INSTR_DESCONOCIDA:        return "instrucción no soportada";
    case ERR_COMBINACION_NO_SOPORTADA: return "combinación de operandos no soportada";
    case ERR_SIMBOLO_DUPLICADO:        return "etiqueta duplicada";
    case ERR_SIMBOLO_INDEFINIDO:       return "etiqueta no definida";
    case ERR_SALTO_FUERA_RANGO:        return "salto corto fuera de rango (-128..127)";
    case ERR_VALOR_FUERA_RANGO:        return "valor fuera de rango para su campo";
    case ERR_SECCION:                  return "sección incorrecta";
    case ERR_SIN_MEMORIA:              return "memoria insuficiente";
    }
    return "error desconocido";
}

void errores_reportar(CodigoError codigo, int num_linea)
{
    errores_reportar_detalle(codigo, num_linea, NULL);
}

void errores_reportar_detalle(CodigoError codigo, int num_linea, const char *detalle)
{
    if (num_linea > 0) fprintf(stderr, "Error (línea %d): %s", num_linea, errores_descripcion(codigo));
    else               fprintf(stderr, "Error: %s", errores_descripcion(codigo));
    if (detalle != NULL && detalle[0] != '\0') fprintf(stderr, ": %s", detalle);
    fputc('\n', stderr);
    total_errores++;
}

void errores_advertir(int num_linea, const char *mensaje)
{
    if (num_linea > 0) fprintf(stderr, "Advertencia (línea %d): %s\n", num_linea, mensaje);
    else               fprintf(stderr, "Advertencia: %s\n", mensaje);
    total_advertencias++;
}

int errores_total(void)      { return total_errores; }
int advertencias_total(void) { return total_advertencias; }
