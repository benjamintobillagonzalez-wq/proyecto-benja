/* ============================================================
 *  tipos.h
 *  Constantes, enumeraciones y registros (struct) compartidos por
 *  todos los módulos del ensamblador IA-32 (32 bits, sintaxis NASM).
 *
 *  Entrega 2: diseño original.
 *  Entrega 4: Operando.tamano, ERR_COMBINACION_NO_SOPORTADA.
 *  Entrega 5: MAX_ID 64, REF_REL32, FMT_D32, EntradaInstr.escape
 *             y EntradaInstr.reg_fijo.
 * ============================================================ */
#ifndef TIPOS_H
#define TIPOS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* ---------- Constantes ---------- */
#define MAX_LINEA        1024    /* caracteres por línea de código fuente      */
#define MAX_ID             64    /* longitud máxima de etiqueta / mnemónico    */
#define MAX_OPERANDOS       2    /* IA-32 básico: destino y origen             */
#define MAX_BYTES_INSTR    15    /* tamaño máximo de una instrucción IA-32     */
#define MAX_BYTES_DATOS  1024    /* bytes máximos por definición de datos      */

#define DIR_BASE_TEXT  0x00403000u   /* dirección base de .text */
#define DIR_BASE_DATA  0x00401000u   /* dirección base de .data */

/* ---------- Enumeraciones ---------- */
typedef enum { SEC_NINGUNA, SEC_DATA, SEC_TEXT } Seccion;

typedef enum {
    LIN_VACIA,          /* línea en blanco, solo comentario o solo etiqueta */
    LIN_DIRECTIVA,      /* section, global, bits                            */
    LIN_DATO,           /* db, dw, dd, resb, resw, resd                     */
    LIN_INSTRUCCION     /* mov, add, jmp, ...                               */
} TipoLinea;

typedef enum {
    OP_NINGUNO,
    OP_REG8,            /* al, bl, cl, dl, ah, bh, ch, dh */
    OP_REG32,           /* eax, ebx, ecx, ...             */
    OP_IMM,             /* inmediato numérico             */
    OP_MEM_REG,         /* [reg] o [reg +/- desplazamiento] */
    OP_ETIQUETA         /* msg, _recorrer, ...            */
} TipoOperando;

/* Formato de codificación (columna Op/En de la referencia IA-32) */
typedef enum {
    FMT_NP,             /* sin operandos (nop)                         */
    FMT_O,              /* opcode + registro (inc, dec, push, pop)     */
    FMT_OI,             /* opcode + registro, luego inmediato          */
    FMT_MR,             /* ModR/M: destino r/m, origen reg             */
    FMT_RM,             /* ModR/M: destino reg, origen r/m             */
    FMT_MI,             /* ModR/M con extensión /n + inmediato         */
    FMT_D8,             /* desplazamiento relativo de 8 bits (SHORT)   */
    FMT_D32,            /* desplazamiento relativo de 32 bits (NEAR)   */
    FMT_I               /* opcode + inmediato (int 0x80, add eax, imm) */
} FormatoCodif;

typedef enum {
    REF_REL8,           /* salto corto: destino - siguiente, 1 byte   */
    REF_REL32,          /* salto cercano: destino - siguiente, 4 bytes */
    REF_ABS32           /* dirección absoluta (mov esi, msg), 4 bytes  */
} TipoReferencia;

typedef enum {
    OK = 0,
    ERR_ARCHIVO,                    /* no se pudo abrir/leer/escribir           */
    ERR_SINTAXIS,                   /* línea mal formada                        */
    ERR_INSTR_DESCONOCIDA,          /* mnemónico que no existe en la tabla      */
    ERR_COMBINACION_NO_SOPORTADA,   /* mnemónico válido, operandos no soportados */
    ERR_SIMBOLO_DUPLICADO,
    ERR_SIMBOLO_INDEFINIDO,
    ERR_SALTO_FUERA_RANGO,          /* rel8 fuera de -128..127                  */
    ERR_VALOR_FUERA_RANGO,          /* inmediato que no cabe en su campo        */
    ERR_SECCION,                    /* instrucción o dato en la sección equivocada */
    ERR_SIN_MEMORIA                 /* malloc falló                             */
} CodigoError;

/* ---------- Registros (struct) ---------- */

/* Un operando ya clasificado por el parser */
typedef struct {
    TipoOperando tipo;
    int          tamano;              /* bits: 8, 32, o 0 si no aplica      */
    int          reg;                 /* 0..7: registro o base de memoria   */
    uint32_t     valor;               /* inmediato o desplazamiento         */
    char         etiqueta[MAX_ID];    /* nombre si tipo == OP_ETIQUETA      */
} Operando;

/* Resultado de analizar UNA línea de código fuente */
typedef struct {
    int       num_linea;
    TipoLinea tipo;
    int       tiene_etiqueta;
    char      etiqueta[MAX_ID];          /* etiqueta que define la línea      */
    char      mnemonico[MAX_ID];         /* mov, db, section, ...             */
    Operando  ops[MAX_OPERANDOS];        /* arreglo de operandos              */
    int       num_ops;
    char      texto_operandos[MAX_LINEA];/* operandos de una directiva/dato   */
    char      texto_original[MAX_LINEA]; /* instrucción normalizada (salida)  */
} LineaAnalizada;

/* Una variante de instrucción de la tabla de equivalencia */
typedef struct {
    char         mnemonico[MAX_ID];
    TipoOperando op1;
    TipoOperando op2;
    FormatoCodif formato;
    uint8_t      escape;      /* 0x0F si el opcode es de dos bytes; 0 si no  */
    uint8_t      opcode;      /* opcode base (p. ej. 0xB8 para mov r32,imm) */
    int          ext_reg;     /* /0../7 para ModR/M; -1 si no aplica        */
    int          tam_imm;     /* bytes del inmediato o desplazamiento       */
    int          reg_fijo;    /* -1, o código de registro obligatorio (EAX) */
} EntradaInstr;

/* Instrucción ya ensamblada (un nodo de la lista de .text).
 * Se conserva en memoria porque la fase 2 puede parchar sus bytes. */
typedef struct {
    uint32_t direccion;
    uint8_t  bytes[MAX_BYTES_INSTR];
    int      tam;
    int      num_linea;
    char     texto[MAX_LINEA];        /* instrucción original normalizada */
} InstruccionEnsamblada;

/* Definición de datos ya generada (un nodo de la lista de .data) */
typedef struct {
    uint32_t direccion;
    uint8_t  bytes[MAX_BYTES_DATOS];
    int      tam;
    int      num_linea;
    char     texto[MAX_LINEA];        /* contenido original: "Hola", 0 */
} DatoEnsamblado;

#endif /* TIPOS_H */
