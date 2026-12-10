section .data
    saludo  db "Hola mundo", 10, 0
    numeros db 1, 2, 3, -1, 0xFF
    palabra dw 0x1234, -2
    doble   dd 100000, 0xDEADBEEF
    texto   dw "abc"
    buffer  resb 4
    tabla   resd 2

section .text
    global _start
_start:
    mov esi, saludo
    mov edi, buffer
    mov ecx, 12
    push numeros
    int 0x80
