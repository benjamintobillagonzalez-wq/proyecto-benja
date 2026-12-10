/* ============================================================
 *  errores.h  -  M10: manejo uniforme de errores y advertencias
 *  Los errores se imprimen en stderr con su número de línea y se
 *  cuentan; ninguno detiene el ensamblado. Las advertencias
 *  (entrega 5: etiqueta sin usar) no impiden generar la salida.
 * ============================================================ */
#ifndef ERRORES_H
#define ERRORES_H

#include "tipos.h"

/* Texto descriptivo de un código de error. */
const char *errores_descripcion(CodigoError codigo);

/* "Error (línea N): descripción" en stderr. num_linea <= 0: sin línea. */
void errores_reportar(CodigoError codigo, int num_linea);

/* Igual, agregando un detalle: "Error (línea N): descripción: detalle". */
void errores_reportar_detalle(CodigoError codigo, int num_linea, const char *detalle);

/* "Advertencia (línea N): mensaje" en stderr. */
void errores_advertir(int num_linea, const char *mensaje);

int  errores_total(void);
int  advertencias_total(void);

#endif /* ERRORES_H */
