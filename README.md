# Ensamblador IA-32 de una sola pasada (C)

**Estructura y programación de computadoras**, Facultad de Ingeniería, UNAM
Alumno: Benjamín Luis Ángel Tobilla González · Profesora: Ariel Adara Mercado Martínez

El programa recibe un archivo fuente en ensamblador x86 de 32 bits (sintaxis NASM) y genera un archivo de texto con:

1. la tabla de símbolos,
2. el mapa de la sección `.data`,
3. el mapa de la sección `.text` (dirección, código máquina e instrucción),
4. el código máquina continuo en hexadecimal.

Direcciones base: `.text` = `0x00403000`, `.data` = `0x00401000`.

Es la implementación de lo diseñado en las entregas 2 a 5. El archivo fuente se lee **una sola vez**. Las etiquetas que se usan antes de definirse se resuelven con *backpatching*, usando la **Tabla de referencias pendientes**.

---

## Compilación

Requiere un compilador de C99 (gcc o clang) y `make`.

```sh
make            # genera el ejecutable ./ensamblador
make pruebas    # compila y ejecuta la batería de pruebas
make clean
```

Sin `make`:

```sh
gcc -Wall -Wextra -std=c99 -Iinclude src/*.c -o ensamblador
```

## Uso

```sh
./ensamblador [opciones] entrada.asm [salida.txt]
```

Los corchetes indican partes **opcionales** y no se escriben. Las opciones van en la misma línea, antes del archivo. Si no se indica la salida, se usa el nombre de la entrada con extensión `.txt` (`hola.asm` → `hola.txt`).

| Opción | Qué imprime | Evidencia de |
|---|---|---|
| `-t` | Tabla de tokens de cada línea: línea, columna, tipo, lexema | Etapa 3 |
| `-p` | Cada línea analizada por el parser: tipo, mnemónico, operandos con tipo, valor y tamaño | Etapa 4 |
| `-r` | Tabla de referencias pendientes antes y después del backpatching | Etapa 5 |
| `-x` | Solo el código máquina, una instrucción por renglón | Etapa 4 |

Ejemplos:

```sh
./ensamblador ejemplos/hola.asm              # escribe ejemplos/hola.txt
./ensamblador -x ejemplos/etapa4.asm         # B8 0A 00 00 00 / BB 14 00 00 00 / 01 D8 / 29 D8
./ensamblador -r ejemplos/etapa5.asm         # muestra el hueco de JMP FIN antes y después
```

### En Windows (PowerShell)

Compilar con MinGW (por ejemplo w64devkit o MSYS2) y ejecutar desde la carpeta del proyecto:

```powershell
make                                          # o: gcc -Wall -Wextra -std=c99 -Iinclude src/*.c -o ensamblador.exe
.\ensamblador.exe ejemplos\hola.asm            # escribe ejemplos\hola.txt
.\ensamblador.exe -x ejemplos\etapa4.asm
.\ensamblador.exe -r ejemplos\etapa5.asm
.\ensamblador.exe -t ejemplos\etapa4.asm
Get-Content -Encoding UTF8 ejemplos\hola.txt  # ver el resultado (o abrirlo en VS Code / Bloc de notas)
```

- El programa cambia la consola a UTF-8 mientras se ejecuta, para que los acentos se vean bien, y al terminar la deja como estaba.
- El archivo de salida está en UTF-8. En Windows PowerShell 5.1, `Get-Content` sin `-Encoding UTF8` muestra mal los acentos; el contenido es correcto.
- Las pruebas son scripts `sh`: se ejecutan con `make pruebas` (o `sh pruebas/ejecutar_pruebas.sh`) si hay un `sh` disponible (Git Bash, MSYS2 o w64devkit). Los fines de línea `\r\n` de Windows se eliminan antes de comparar.

### Salida y errores

- Los errores van a `stderr` con el formato `Error (línea N): descripción: detalle`. Ningún error detiene el ensamblado, así que se reportan todos.
- Si hubo errores **no** se genera el archivo de salida y el programa termina con código 1.
- Las advertencias (por ejemplo, una etiqueta definida y nunca usada) no impiden generar la salida.

---

## Módulos

| Módulo | Archivos | Responsabilidad | Entrega |
|---|---|---|---|
| M1 lectura | `lectura.h/.c` | Abre el archivo, lo lee línea por línea y guarda cada línea en un arreglo dinámico (`ListaLineas`) con su número. No interpreta nada | 2, 3 |
| M2a léxico | `tokens.h/.c`, `lexico.h/.c` | Divide cada línea en tokens con una tabla de decisión por carácter. Para clasificar una palabra prueba en orden: mnemónico, registro, directiva, etiqueta (`:`) e identificador. No valida instrucciones | 3 |
| M2b parser | `parser.h/.c`, `analizador.h/.c` | Agrupa los tokens con una máquina de estados y llena una `LineaAnalizada` (etiqueta, mnemónico o directiva, operandos con tipo, valor y tamaño). Detecta errores sintácticos. No busca opcodes | 4 |
| M3 tabla de equivalencia | `tabla_instr.h/.c` | Diccionario (mnemónico) de Listas de variantes `EntradaInstr`: opcode, formato, extensión `/n`, tamaño del inmediato y registro fijo | 2, 4, 5 |
| M4 símbolos | `simbolos.h/.c` | Tabla de símbolos (Diccionario + Lista). Guarda la dirección y si la etiqueta está definida y usada; detecta duplicados | 2, 5 |
| M5 referencias | `referencias.h/.c` | Tabla de referencias pendientes: guarda cada uso de una etiqueta todavía no definida | 2, 5 |
| M6 datos | `datos.h/.c` | `section .data/.text`; `db`, `dw`, `dd` (cadenas en ASCII, números en little-endian); `resb`, `resw`, `resd` | 2 |
| M7 codificador | `codificador.h/.c` | Construye los bytes por **formato** (NP, O, OI, MR, RM, MI, I, D8, D32): ModR/M, desplazamientos de memoria, little-endian y desplazamientos relativos en complemento a dos. También parcha los huecos | 2, 4, 5 |
| M8 ensamblador | `ensamblador.h/.c` | Fase 1 (pasada única) y fase 2 (backpatching en memoria) | 2, 5 |
| M9 salida | `salida.h/.c` | Archivo de resultados y trazas (`-t`, `-p`, `-r`, `-x`) | 2 |
| M10 errores | `errores.h/.c` | Mensajes con número de línea; cuenta errores y advertencias | 2 |
| M11 estructuras | `estructuras.h/.c` | Lista enlazada y Diccionario (tabla hash, djb2, 64 cubetas) genéricos | 2 |
| Principal | `main.c` | Solo coordina: lectura → tabla → ensamblador → salida → liberar memoria | 2 |

### Flujo

```
FASE 1 (una sola lectura de las líneas)
  línea → léxico → parser → ¿etiqueta? → tabla de símbolos
                          → ¿instrucción? → tabla de equivalencia → codificador
                                ├─ etiqueta ya definida: se calcula de inmediato
                                └─ etiqueta aún no definida: hueco en ceros y entrada
                                   en la Tabla de referencias pendientes
                          → ¿dato? → módulo de datos
FASE 2 (en memoria, sin volver a leer el archivo)
  para cada referencia pendiente: buscar la etiqueta, calcular el desplazamiento
  (o la dirección absoluta), escribirlo en el hueco y marcarla como resuelta
  → advertir etiquetas sin usar → escribir la salida si no hubo errores
```

---

## Decisiones de diseño (de las entregas 2 a 5)

- **Una sola pasada.** El archivo se lee una vez. La fase 2 solo recorre la Tabla de referencias pendientes, que ya está en memoria.
- **Tamaño fijo antes de conocer la etiqueta.** El tamaño de una instrucción depende de cómo está escrita, no del valor de la etiqueta. Por eso el contador de ubicación es correcto aunque el hueco todavía esté vacío.
- **Saltos.** Son de 32 bits por defecto (`JMP` = `E9 cd`, `Jcc` = `0F 8x cd`). Con `SHORT` son de 8 bits (`EB cb`, `7x cb`) y se verifica el rango −128..127. `NEAR` se acepta y equivale al valor por defecto.
- **Referencias absolutas.** `mov esi, msg` y `push msg` funcionan aunque `msg` se defina después: el hueco de 4 bytes se marca `REF_ABS32`.
- **Referencias resueltas.** No se borran de la tabla; se marcan `resuelta = true`, así se puede imprimir la tabla antes y después.
- **Puntero estable.** Cada instrucción vive en su propio nodo de la lista, por lo que el puntero de la referencia siempre es válido. El índice en el búfer equivale a `(dirección − 0x00403000) + posición`.
- **Tokens agregados.** `TOKEN_ETIQUETA` (palabra seguida de `:`) y `TOKEN_CADENA` (texto entre comillas).
- **Etiquetas.**
  - Una etiqueta declarada con `global` (como `_start`) cuenta como usada.
  - Una etiqueta sin `:` delante de `db`/`dw`/`dd` también es etiqueta (`msg db "Hola", 0`).
  - Las etiquetas distinguen mayúsculas; los mnemónicos, registros y directivas no.
- **Sección por omisión.** Si el archivo no tiene `section`, las instrucciones van a `.text`, como en las pruebas de las etapas 4 y 5. Las definiciones de datos deben estar en `section .data`.

## Instrucciones soportadas

| Instrucción | Formas |
|---|---|
| `MOV` | `r32, imm32` (`B8+r`), `r8, imm8` (`B0+r`), `r32, etiqueta` (dirección absoluta), `r, r` (`89`/`88`), `r, [mem]` (`8B`/`8A`), `[mem], r` (`89`/`88`) |
| `ADD`, `SUB`, `CMP` | `r, r`, `r32, [mem]`, `[mem], r32`, `EAX, imm32` (`05`/`2D`/`3D`), `r32, imm32` (`81 /n`), `r8, imm8` (`80 /n`) |
| `XOR`, `AND`, `OR` | `r, r`, `EAX, imm32`, `r32, imm32` (`81 /n`), `r8, imm8` (`80 /n`) |
| `INC`, `DEC`, `PUSH`, `POP` | `r32` (`40+r`, `48+r`, `50+r`, `58+r`); `PUSH imm32` y `PUSH etiqueta` (`68 id`) |
| `INT` | `imm8` (`CD ib`) |
| `NOP` | `90` |
| `JMP`, `JE`, `JNE`, `JG`, `JL`, `JGE`, `JLE` | `etiqueta` (rel32), `SHORT etiqueta` (rel8), `NEAR etiqueta` (rel32) |

- **Memoria:** se admite `[reg]` y `[reg ± número]`, con desplazamiento de 8 o 32 bits según el valor.
- **No se admite:**
  - `[esp]`, porque requiere SIB;
  - una operación de memoria con inmediato (`mov [esi], 5`), porque su tamaño es ambiguo;
  - mezclar tamaños de registro;
  - salto a registro.

  En esos casos se reporta *combinación de operandos no soportada*.
- **Directivas:** `BITS 32` (también como `[BITS 32]`), `section .data` / `section .text`, `global`, `db`, `dw`, `dd`, `resb`, `resw`, `resd`.
- **Números:** decimal, `0x...` y sufijo `h`; los inmediatos pueden ser negativos (`-1`).

### Diferencias conocidas con NASM

El codificador sigue las codificaciones del ejemplo de los apuntes de la profesora. En tres casos NASM elige otra forma, también válida en IA-32:

| Instrucción | Este ensamblador (ejemplo de los apuntes) | NASM |
|---|---|---|
| `cmp al, 0` (y en general `op r8, imm8`) | `80 F8 00` (`80 /n ib`) | `3C 00` (forma corta de AL) |
| `xor ebx, ebx` | `33 DB` (`33 /r`) | `31 DB` (`31 /r`) |
| `je etiqueta` (sin tamaño) | `0F 84 cd` (rel32, entrega 5) | con `-O0`, `74 cb` (corto) |

Para comparar contra NASM, los archivos de prueba escriben `NEAR` o `SHORT` en los saltos condicionales. `ejemplos/hola.asm` usa `je SHORT` y `jmp SHORT` para reproducir el ejemplo de los apuntes. Con los tamaños de instrucción de esa misma tabla, `_fin_cadena` queda en `0x0040300F`, el `je` es `74 03` y el `jmp` es `EB F6`; NASM da los mismos bytes.

---

## Pruebas

```sh
sh pruebas/ejecutar_pruebas.sh       # 56 pruebas
sh pruebas/comparar_nasm.sh          # compara bytes contra nasm -f bin -O0 (si está instalado)
sh pruebas/generar_evidencias.sh     # regenera pruebas/evidencias.txt
```

| Archivos | Qué prueban |
|---|---|
| `lex_*.asm` + `.tokens` | Los 20 casos del léxico de la etapa 3: instrucción sencilla, dos operandos, corchetes, decimal, hexadecimal, etiquetas, directivas, comentarios, línea vacía, mayúsculas, caracteres y números no reconocidos, cadena, archivo inexistente y archivo vacío |
| `ok_e4_*` | Archivo de prueba de la etapa 4 (`B8 0A 00 00 00`, `BB 14 00 00 00`, `01 D8`, `29 D8`) y variantes |
| `err_e4_*` | Operando faltante, falta de coma, demasiados operandos, corchete sin cerrar, carácter no reconocido y combinaciones no soportadas |
| `ok_e5_*` | Salto hacia adelante y hacia atrás, varios saltos a la misma etiqueta, mezcla de rel8 y rel32, salto a sí mismo, `SHORT` en el límite (+125) y etiqueta sin usar (advertencia) |
| `err_e5_*` | Etiqueta inexistente, etiqueta duplicada, `SHORT` fuera de rango hacia adelante (+130) y hacia atrás (−132), `SHORT` sin etiqueta, salto a registro y varios errores en un archivo |
| `ok_hola`, `ok_datos_despues`, `ok_memoria`, `err_*` (secciones) | Programa completo, referencia absoluta hacia adelante, direccionamiento a memoria y errores de sección |

`pruebas/evidencias.txt` contiene la compilación, el resultado de todas las pruebas, la comparación con NASM, las trazas de cada etapa, las salidas completas de `hola.asm`, `etapa5.asm` y `datos.asm`, y la revisión con `valgrind` (sin fugas de memoria).

## Organización

```
ensamblador_final/
├── Makefile
├── README.md
├── include/      un .h por módulo + tipos.h (constantes, enum y struct compartidos)
├── src/          un .c por módulo + main.c
├── ejemplos/     hola.asm, etapa4.asm, etapa5.asm, datos.asm (y su salida .txt)
└── pruebas/      archivos de prueba, scripts y evidencias.txt
```

## Limitaciones

- Solo hay secciones `.data` y `.text`; no hay `.bss`.
- No hay direccionamiento con SIB (índice y escala) ni expresiones como `msg + 4`.
- La salida es el listado de texto descrito arriba. No se genera ELF ni se enlaza.
- Las líneas de más de 1023 caracteres se truncan, con una advertencia.
