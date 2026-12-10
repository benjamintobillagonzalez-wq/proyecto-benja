/* ============================================================
 *  codificador.h  -  M7: codificación de instrucciones IA-32
 *  Construye los bytes de una instrucción según su formato y
 *  escribe (o parcha) desplazamientos y direcciones de etiquetas.
 *  No lee archivos ni consulta tablas.
 * ============================================================ */
#ifndef CODIFICADOR_H
#define CODIFICADOR_H

#include "tipos.h"

/* base + código del registro (B8h + 6 = BEh). */
uint8_t codificador_opcode_con_registro(uint8_t base, int reg);

/* (mod << 6) | (reg << 3) | rm */
uint8_t codificador_modrm(int mod, int reg, int rm);

/* Escribe n bytes de 'valor' en little-endian (byte bajo primero). */
void codificador_little_endian(uint32_t valor, int n, uint8_t *destino);

/* d = destino - siguiente (con signo). tam = 1: error si no cabe en -128..127.
 * Escribe d en complemento a dos y little-endian. (entrega 5) */
CodigoError codificador_desplazamiento(uint32_t destino, uint32_t siguiente, int tam, uint8_t *salida);

/* Codifica una instrucción. dir_etiqueta: dirección de la etiqueta que usa
 * la instrucción, o NULL si no usa etiqueta o aún no está definida; en ese
 * caso deja un hueco en ceros y devuelve su posición en *offset_hueco
 * (-1 si no quedó hueco). */
CodigoError codificador_instruccion(const EntradaInstr *entrada, const LineaAnalizada *linea,
                                    uint32_t dir_instr, const uint32_t *dir_etiqueta,
                                    InstruccionEnsamblada *salida, int *offset_hueco);

/* Rellena un hueco ya generado (fase 2). REF_REL8/REF_REL32: destino - siguiente;
 * REF_ABS32: la dirección completa. */
CodigoError codificador_parchar(InstruccionEnsamblada *instr, uint32_t posicion, uint8_t tam,
                                TipoReferencia tipo, uint32_t destino, uint32_t siguiente);

#endif /* CODIFICADOR_H */
