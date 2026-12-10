/* ============================================================
 *  codificador.c  -  M7: codificación de instrucciones IA-32
 *  Implementa FORMATOS (no mnemónicos): NP, O, OI, MR, RM, MI, I,
 *  D8 y D32. Los bytes se calculan; no hay resultados precalculados.
 * ============================================================ */
#include <string.h>
#include "codificador.h"

#define REG_ESP 4
#define REG_EBP 5

uint8_t codificador_opcode_con_registro(uint8_t base, int reg)
{
    return (uint8_t)(base + reg);
}

uint8_t codificador_modrm(int mod, int reg, int rm)
{
    return (uint8_t)((mod << 6) | (reg << 3) | rm);
}

void codificador_little_endian(uint32_t valor, int n, uint8_t *destino)
{
    for (int k = 0; k < n; k++)
        destino[k] = (uint8_t)((valor >> (8 * k)) & 0xFF);
}

CodigoError codificador_desplazamiento(uint32_t destino, uint32_t siguiente, int tam, uint8_t *salida)
{
    int32_t d = (int32_t)(destino - siguiente);          /* resta en 32 bits; el cast da el signo */
    if (tam == 1 && (d < -128 || d > 127)) return ERR_SALTO_FUERA_RANGO;
    codificador_little_endian((uint32_t)d, tam, salida);
    return OK;
}

/* ---------- auxiliares ---------- */

static void poner(InstruccionEnsamblada *s, uint8_t b)
{
    s->bytes[s->tam++] = b;
}

/* ¿Cabe 'v' en un campo de 'tam' bytes (como número con o sin signo)? */
static int cabe(uint32_t v, int tam)
{
    if (tam >= 4) return 1;
    if (tam == 1) return v <= 0xFFu || v >= 0xFFFFFF80u;
    if (tam == 2) return v <= 0xFFFFu || v >= 0xFFFF8000u;
    return 1;
}

/* Byte ModR/M (+ desplazamiento) para un operando r/m que es registro o [reg + disp]. */
static CodigoError poner_rm(InstruccionEnsamblada *s, int campo_reg, const Operando *rm)
{
    if (rm->tipo == OP_REG32 || rm->tipo == OP_REG8) {
        poner(s, codificador_modrm(3, campo_reg, rm->reg));          /* mod = 11 */
        return OK;
    }
    if (rm->tipo != OP_MEM_REG) return ERR_COMBINACION_NO_SOPORTADA;
    if (rm->reg == REG_ESP) return ERR_COMBINACION_NO_SOPORTADA;      /* requiere SIB */
    int32_t disp = (int32_t)rm->valor;
    if (disp == 0 && rm->reg != REG_EBP) {
        poner(s, codificador_modrm(0, campo_reg, rm->reg));          /* [reg]          */
    } else if (disp >= -128 && disp <= 127) {
        poner(s, codificador_modrm(1, campo_reg, rm->reg));          /* [reg + disp8]  */
        poner(s, (uint8_t)disp);
    } else {
        poner(s, codificador_modrm(2, campo_reg, rm->reg));          /* [reg + disp32] */
        codificador_little_endian((uint32_t)disp, 4, &s->bytes[s->tam]);
        s->tam += 4;
    }
    return OK;
}

/* Inmediato numérico o dirección de etiqueta (abs32), de 'tam' bytes. */
static CodigoError poner_inmediato(InstruccionEnsamblada *s, const Operando *op, int tam,
                                   const uint32_t *dir_etiqueta, int *offset_hueco)
{
    if (op->tipo == OP_ETIQUETA) {
        if (dir_etiqueta != NULL) codificador_little_endian(*dir_etiqueta, tam, &s->bytes[s->tam]);
        else { memset(&s->bytes[s->tam], 0, (size_t)tam); *offset_hueco = s->tam; }
    } else {
        if (!cabe(op->valor, tam)) return ERR_VALOR_FUERA_RANGO;
        codificador_little_endian(op->valor, tam, &s->bytes[s->tam]);
    }
    s->tam += tam;
    return OK;
}

CodigoError codificador_instruccion(const EntradaInstr *e, const LineaAnalizada *l,
                                    uint32_t dir_instr, const uint32_t *dir_etiqueta,
                                    InstruccionEnsamblada *s, int *offset_hueco)
{
    const Operando *op1 = &l->ops[0];
    const Operando *op2 = &l->ops[1];
    s->tam = 0;
    s->direccion = dir_instr;
    *offset_hueco = -1;

    if (e->escape != 0) poner(s, e->escape);

    switch (e->formato) {
    case FMT_NP:                                     /* nop */
        poner(s, e->opcode);
        return OK;

    case FMT_O:                                      /* inc/dec/push/pop r32 */
        poner(s, codificador_opcode_con_registro(e->opcode, op1->reg));
        return OK;

    case FMT_OI:                                     /* mov reg, imm / mov reg, etiqueta */
        poner(s, codificador_opcode_con_registro(e->opcode, op1->reg));
        return poner_inmediato(s, op2, e->tam_imm, dir_etiqueta, offset_hueco);

    case FMT_MR:                                     /* destino r/m, origen reg */
        poner(s, e->opcode);
        return poner_rm(s, op2->reg, op1);

    case FMT_RM:                                     /* destino reg, origen r/m */
        poner(s, e->opcode);
        return poner_rm(s, op1->reg, op2);

    case FMT_MI: {                                   /* 81 /n id, 80 /n ib */
        poner(s, e->opcode);
        CodigoError rc = poner_rm(s, e->ext_reg, op1);
        if (rc != OK) return rc;
        return poner_inmediato(s, op2, e->tam_imm, dir_etiqueta, offset_hueco);
    }

    case FMT_I: {                                    /* int 0x80, add eax, imm, push imm */
        poner(s, e->opcode);
        const Operando *imm = (l->num_ops == 2) ? op2 : op1;
        return poner_inmediato(s, imm, e->tam_imm, dir_etiqueta, offset_hueco);
    }

    case FMT_D8:
    case FMT_D32: {                                  /* jmp / jcc etiqueta */
        poner(s, e->opcode);
        int n = e->tam_imm;
        uint32_t siguiente = dir_instr + (uint32_t)(s->tam + n);
        CodigoError rc = OK;
        if (dir_etiqueta != NULL) rc = codificador_desplazamiento(*dir_etiqueta, siguiente, n, &s->bytes[s->tam]);
        else { memset(&s->bytes[s->tam], 0, (size_t)n); *offset_hueco = s->tam; }
        s->tam += n;
        return rc;
    }
    }
    return ERR_COMBINACION_NO_SOPORTADA;
}

CodigoError codificador_parchar(InstruccionEnsamblada *instr, uint32_t posicion, uint8_t tam,
                                TipoReferencia tipo, uint32_t destino, uint32_t siguiente)
{
    if (tipo == REF_ABS32) {
        codificador_little_endian(destino, tam, &instr->bytes[posicion]);
        return OK;
    }
    return codificador_desplazamiento(destino, siguiente, tam, &instr->bytes[posicion]);
}
