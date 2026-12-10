/* ============================================================
 *  tabla_instr.c  -  M3: tabla de equivalencia (referencia IA-32)
 * ============================================================ */
#include <stdlib.h>
#include <string.h>
#include "tabla_instr.h"
#include "analizador.h"

#define R8   OP_REG8
#define R32  OP_REG32
#define IMM  OP_IMM
#define MEM  OP_MEM_REG
#define ETQ  OP_ETIQUETA
#define NO   OP_NINGUNO

/* mnemónico, op1, op2, formato, escape, opcode, /n, tam_imm, reg_fijo */
static const EntradaInstr TABLA[] = {
    /* ---- MOV ---- */
    { "MOV", R32, IMM, FMT_OI, 0, 0xB8, -1, 4, -1 },   /* mov r32, imm32   B8+r id   */
    { "MOV", R32, ETQ, FMT_OI, 0, 0xB8, -1, 4, -1 },   /* mov r32, etiqueta (abs32)  */
    { "MOV", R8,  IMM, FMT_OI, 0, 0xB0, -1, 1, -1 },   /* mov r8, imm8     B0+r ib   */
    { "MOV", R32, R32, FMT_MR, 0, 0x89, -1, 0, -1 },   /* mov r/m32, r32   89 /r     */
    { "MOV", R8,  R8,  FMT_MR, 0, 0x88, -1, 0, -1 },   /* mov r/m8, r8     88 /r     */
    { "MOV", MEM, R32, FMT_MR, 0, 0x89, -1, 0, -1 },
    { "MOV", MEM, R8,  FMT_MR, 0, 0x88, -1, 0, -1 },
    { "MOV", R32, MEM, FMT_RM, 0, 0x8B, -1, 0, -1 },   /* mov r32, r/m32   8B /r     */
    { "MOV", R8,  MEM, FMT_RM, 0, 0x8A, -1, 0, -1 },   /* mov r8, r/m8     8A /r     */

    /* ---- ADD ---- */
    { "ADD", R32, R32, FMT_MR, 0, 0x01, -1, 0, -1 },   /* add r/m32, r32   01 /r     */
    { "ADD", R8,  R8,  FMT_MR, 0, 0x00, -1, 0, -1 },
    { "ADD", MEM, R32, FMT_MR, 0, 0x01, -1, 0, -1 },
    { "ADD", R32, MEM, FMT_RM, 0, 0x03, -1, 0, -1 },
    { "ADD", R32, IMM, FMT_I,  0, 0x05, -1, 4,  0 },   /* add eax, imm32   05 id     */
    { "ADD", R32, IMM, FMT_MI, 0, 0x81,  0, 4, -1 },   /* add r/m32, imm32 81 /0 id  */
    { "ADD", R8,  IMM, FMT_MI, 0, 0x80,  0, 1, -1 },   /* add r/m8, imm8   80 /0 ib  */

    /* ---- SUB ---- */
    { "SUB", R32, R32, FMT_MR, 0, 0x29, -1, 0, -1 },
    { "SUB", R8,  R8,  FMT_MR, 0, 0x28, -1, 0, -1 },
    { "SUB", MEM, R32, FMT_MR, 0, 0x29, -1, 0, -1 },
    { "SUB", R32, MEM, FMT_RM, 0, 0x2B, -1, 0, -1 },
    { "SUB", R32, IMM, FMT_I,  0, 0x2D, -1, 4,  0 },   /* sub eax, imm32   2D id     */
    { "SUB", R32, IMM, FMT_MI, 0, 0x81,  5, 4, -1 },   /* sub r/m32, imm32 81 /5 id  */
    { "SUB", R8,  IMM, FMT_MI, 0, 0x80,  5, 1, -1 },

    /* ---- CMP ---- */
    { "CMP", R32, R32, FMT_MR, 0, 0x39, -1, 0, -1 },
    { "CMP", R8,  R8,  FMT_MR, 0, 0x38, -1, 0, -1 },
    { "CMP", MEM, R32, FMT_MR, 0, 0x39, -1, 0, -1 },
    { "CMP", R32, MEM, FMT_RM, 0, 0x3B, -1, 0, -1 },
    { "CMP", R32, IMM, FMT_I,  0, 0x3D, -1, 4,  0 },   /* cmp eax, imm32   3D id     */
    { "CMP", R32, IMM, FMT_MI, 0, 0x81,  7, 4, -1 },   /* cmp r/m32, imm32 81 /7 id  */
    { "CMP", R8,  IMM, FMT_MI, 0, 0x80,  7, 1, -1 },   /* cmp r/m8, imm8   80 /7 ib  */

    /* ---- XOR (forma del ejemplo: 33 /r) ---- */
    { "XOR", R32, R32, FMT_RM, 0, 0x33, -1, 0, -1 },   /* xor r32, r/m32   33 /r     */
    { "XOR", R8,  R8,  FMT_RM, 0, 0x32, -1, 0, -1 },
    { "XOR", R32, IMM, FMT_I,  0, 0x35, -1, 4,  0 },
    { "XOR", R32, IMM, FMT_MI, 0, 0x81,  6, 4, -1 },
    { "XOR", R8,  IMM, FMT_MI, 0, 0x80,  6, 1, -1 },

    /* ---- AND / OR ---- */
    { "AND", R32, R32, FMT_MR, 0, 0x21, -1, 0, -1 },
    { "AND", R8,  R8,  FMT_MR, 0, 0x20, -1, 0, -1 },
    { "AND", R32, IMM, FMT_I,  0, 0x25, -1, 4,  0 },
    { "AND", R32, IMM, FMT_MI, 0, 0x81,  4, 4, -1 },
    { "AND", R8,  IMM, FMT_MI, 0, 0x80,  4, 1, -1 },
    { "OR",  R32, R32, FMT_MR, 0, 0x09, -1, 0, -1 },
    { "OR",  R8,  R8,  FMT_MR, 0, 0x08, -1, 0, -1 },
    { "OR",  R32, IMM, FMT_I,  0, 0x0D, -1, 4,  0 },
    { "OR",  R32, IMM, FMT_MI, 0, 0x81,  1, 4, -1 },
    { "OR",  R8,  IMM, FMT_MI, 0, 0x80,  1, 1, -1 },

    /* ---- INC / DEC / PUSH / POP / INT / NOP ---- */
    { "INC",  R32, NO, FMT_O,  0, 0x40, -1, 0, -1 },   /* inc r32   40+r */
    { "DEC",  R32, NO, FMT_O,  0, 0x48, -1, 0, -1 },   /* dec r32   48+r */
    { "PUSH", R32, NO, FMT_O,  0, 0x50, -1, 0, -1 },   /* push r32  50+r */
    { "PUSH", IMM, NO, FMT_I,  0, 0x68, -1, 4, -1 },   /* push imm32 68 id */
    { "PUSH", ETQ, NO, FMT_I,  0, 0x68, -1, 4, -1 },   /* push etiqueta (abs32) */
    { "POP",  R32, NO, FMT_O,  0, 0x58, -1, 0, -1 },   /* pop r32   58+r */
    { "INT",  IMM, NO, FMT_I,  0, 0xCD, -1, 1, -1 },   /* int imm8  CD ib */
    { "NOP",  NO,  NO, FMT_NP, 0, 0x90, -1, 0, -1 },

    /* ---- Saltos (entrega 5): rel32 por defecto, rel8 con SHORT ---- */
    { "JMP", ETQ, NO, FMT_D32, 0x00, 0xE9, -1, 4, -1 },
    { "JMP", ETQ, NO, FMT_D8,  0x00, 0xEB, -1, 1, -1 },
    { "JE",  ETQ, NO, FMT_D32, 0x0F, 0x84, -1, 4, -1 },
    { "JE",  ETQ, NO, FMT_D8,  0x00, 0x74, -1, 1, -1 },
    { "JNE", ETQ, NO, FMT_D32, 0x0F, 0x85, -1, 4, -1 },
    { "JNE", ETQ, NO, FMT_D8,  0x00, 0x75, -1, 1, -1 },
    { "JG",  ETQ, NO, FMT_D32, 0x0F, 0x8F, -1, 4, -1 },
    { "JG",  ETQ, NO, FMT_D8,  0x00, 0x7F, -1, 1, -1 },
    { "JL",  ETQ, NO, FMT_D32, 0x0F, 0x8C, -1, 4, -1 },
    { "JL",  ETQ, NO, FMT_D8,  0x00, 0x7C, -1, 1, -1 },
    { "JGE", ETQ, NO, FMT_D32, 0x0F, 0x8D, -1, 4, -1 },
    { "JGE", ETQ, NO, FMT_D8,  0x00, 0x7D, -1, 1, -1 },
    { "JLE", ETQ, NO, FMT_D32, 0x0F, 0x8E, -1, 4, -1 },
    { "JLE", ETQ, NO, FMT_D8,  0x00, 0x7E, -1, 1, -1 },
};

static void liberar_lista(void *p)
{
    lista_destruir((Lista *)p, NULL);      /* las entradas son estáticas */
    free(p);
}

CodigoError tabla_instr_inicializar(TablaInstr *t)
{
    diccionario_inicializar(&t->por_mnemonico);
    for (size_t i = 0; i < sizeof TABLA / sizeof TABLA[0]; i++) {
        Lista *variantes = diccionario_buscar(&t->por_mnemonico, TABLA[i].mnemonico);
        if (variantes == NULL) {
            variantes = malloc(sizeof *variantes);
            if (variantes == NULL) return ERR_SIN_MEMORIA;
            lista_inicializar(variantes);
            if (diccionario_insertar(&t->por_mnemonico, TABLA[i].mnemonico, variantes) != OK) {
                free(variantes);
                return ERR_SIN_MEMORIA;
            }
        }
        if (lista_agregar(variantes, (void *)&TABLA[i]) != OK) return ERR_SIN_MEMORIA;
    }
    return OK;
}

static int coincide_operando(TipoOperando esperado, const Operando *op, int tam_imm)
{
    TipoOperando real = (op != NULL) ? op->tipo : OP_NINGUNO;
    if (esperado != real) return 0;
    if (real == OP_ETIQUETA && op->tamano != 8 * tam_imm) return 0;   /* SHORT o NEAR */
    return 1;
}

const EntradaInstr *tabla_instr_buscar(const TablaInstr *t, const char *mnemonico,
                                       const Operando *op1, const Operando *op2)
{
    char clave[MAX_ID];
    analizador_mayusculas(clave, mnemonico, MAX_ID);
    const Lista *variantes = diccionario_buscar(&t->por_mnemonico, clave);
    if (variantes == NULL) return NULL;
    for (const NodoLista *n = variantes->primero; n != NULL; n = n->siguiente) {
        const EntradaInstr *v = n->dato;
        if (!coincide_operando(v->op1, op1, v->tam_imm)) continue;
        if (!coincide_operando(v->op2, op2, v->tam_imm)) continue;
        if (v->reg_fijo >= 0 && (op1 == NULL || op1->reg != v->reg_fijo)) continue;  /* forma de EAX */
        return v;
    }
    return NULL;
}

int tabla_instr_existe(const TablaInstr *t, const char *mnemonico)
{
    char clave[MAX_ID];
    analizador_mayusculas(clave, mnemonico, MAX_ID);
    return diccionario_buscar(&t->por_mnemonico, clave) != NULL;
}

int tabla_instr_tamano(const EntradaInstr *e)
{
    int n = (e->escape ? 1 : 0) + 1;
    if (e->formato == FMT_MR || e->formato == FMT_RM || e->formato == FMT_MI) n += 1;  /* ModR/M */
    return n + e->tam_imm;
}

void tabla_instr_destruir(TablaInstr *t)
{
    diccionario_destruir(&t->por_mnemonico, liberar_lista);
}
