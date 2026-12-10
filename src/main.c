
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lectura.h"
#include "tabla_instr.h"
#include "ensamblador.h"
#include "salida.h"
#include "errores.h"


#ifdef _WIN32
__declspec(dllimport) unsigned int __stdcall GetConsoleOutputCP(void);
__declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int pagina);
static unsigned int pagina_original = 0;
static void restaurar_consola(void)
{
    if (pagina_original != 0) SetConsoleOutputCP(pagina_original);
}
static void preparar_consola(void)
{
    pagina_original = GetConsoleOutputCP();          /* 0 si no hay consola */
    if (pagina_original != 0 && pagina_original != 65001 && SetConsoleOutputCP(65001))
        atexit(restaurar_consola);
    else
        pagina_original = 0;
}
#else
static void preparar_consola(void) { }
#endif

static void uso(const char *prog)
{
    fprintf(stderr,
            "Uso: %s [opciones] entrada.asm [salida.txt]\n"
            "  (los corchetes indican partes opcionales: no se escriben)\n"
            "Opciones (van antes del archivo, en la misma línea):\n"
            "  -t  tabla de tokens (etapa 3)\n"
            "  -p  líneas analizadas por el parser (etapa 4)\n"
            "  -r  Tabla de referencias pendientes antes/después del backpatching (etapa 5)\n"
            "  -x  solo el código máquina, una instrucción por renglón\n"
            "Si no se indica salida, se usa el nombre de la entrada con extensión .txt\n"
            "Ejemplos:\n"
            "  %s ejemplos/hola.asm          (escribe ejemplos/hola.txt)\n"
            "  %s -x ejemplos/etapa4.asm\n"
            "  %s -r ejemplos/etapa5.asm resultado.txt\n", prog, prog, prog, prog);
}

static void nombre_salida(const char *entrada, char *destino, size_t max)
{
    size_t n = strlen(entrada);
    if (n > 4 && strcmp(entrada + n - 4, ".asm") == 0) n -= 4;
    snprintf(destino, max, "%.*s.txt", (int)n, entrada);
}

int main(int argc, char *argv[])
{
    int tokens = 0, lineas_p = 0, refs = 0, solo_hex = 0;
    const char *entrada = NULL, *salida = NULL;

    preparar_consola();

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-t") == 0)      tokens = 1;
        else if (strcmp(argv[i], "-p") == 0) lineas_p = 1;
        else if (strcmp(argv[i], "-r") == 0) refs = 1;
        else if (strcmp(argv[i], "-x") == 0) solo_hex = 1;
        else if (strcmp(argv[i], "-h") == 0) { uso(argv[0]); return 0; }
        else if (argv[i][0] == '-' && argv[i][1] != '\0') { uso(argv[0]); return 1; }
        else if (entrada == NULL) entrada = argv[i];
        else if (salida == NULL)  salida = argv[i];
        else { uso(argv[0]); return 1; }
    }
    if (entrada == NULL) { uso(argv[0]); return 1; }

    char ruta_salida[1024];
    if (salida == NULL) { nombre_salida(entrada, ruta_salida, sizeof ruta_salida); salida = ruta_salida; }
    if (strcmp(salida, entrada) == 0) {
        fprintf(stderr, "Error: el archivo de salida no puede ser el mismo que la entrada\n");
        return 1;
    }

    /* 1. Lectura del archivo fuente (una sola vez) */
    ListaLineas lineas;
    if (lectura_leer_archivo(entrada, &lineas) != 0) return 1;

    /* 2. Tabla de equivalencia */
    TablaInstr tabla;
    if (tabla_instr_inicializar(&tabla) != OK) {
        errores_reportar(ERR_SIN_MEMORIA, 0);
        lectura_liberar(&lineas);
        return 1;
    }

    /* 3. Fase 1 + fase 2 */
    Ensamblador e;
    ensamblador_iniciar(&e);
    e.traza_tokens = tokens;
    e.traza_lineas = lineas_p;
    e.traza_referencias = refs;
    ensamblador_ejecutar(&e, &tabla, &lineas);

    /* 4. Salida, solo si no hubo errores */
    int codigo_salida = 0;
    if (errores_total() > 0) {
        fprintf(stderr, "Ensamblado con %d error(es); no se generó el archivo de salida.\n", errores_total());
        codigo_salida = 1;
    } else if (salida_generar(salida, entrada, &e.simbolos, &e.resultado) != OK) {
        codigo_salida = 1;
    } else if (solo_hex) {
        for (const NodoLista *k = e.resultado.codigo.primero; k != NULL; k = k->siguiente)
            salida_imprimir_hex(stdout, k->dato);
    } else {
        int bytes_codigo = 0, bytes_datos = 0;
        for (const NodoLista *k = e.resultado.codigo.primero; k != NULL; k = k->siguiente)
            bytes_codigo += ((const InstruccionEnsamblada *)k->dato)->tam;
        for (const NodoLista *k = e.resultado.datos.primero; k != NULL; k = k->siguiente)
            bytes_datos += ((const DatoEnsamblado *)k->dato)->tam;
        printf("Ensamblado sin errores (%d advertencia(s)).\n", advertencias_total());
        printf("  Código (.text): %d bytes en %d instrucciones\n", bytes_codigo, e.resultado.codigo.cantidad);
        printf("  Datos  (.data): %d bytes en %d definiciones\n", bytes_datos, e.resultado.datos.cantidad);
        printf("  Salida: %s\n", salida);
    }

    /* 5. Liberar memoria */
    ensamblador_destruir(&e);
    tabla_instr_destruir(&tabla);
    lectura_liberar(&lineas);
    return codigo_salida;
}
