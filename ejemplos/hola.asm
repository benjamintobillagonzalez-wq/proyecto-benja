section .data
    msg db "Hola", 0

section .text
    global _start

_start:
    mov esi, msg
_recorrer:
    mov al, [esi]
    cmp al, 0
    je SHORT _fin_cadena      ; SHORT: salto de 8 bits, como en el ejemplo
    inc esi
    jmp SHORT _recorrer
_fin_cadena:
    mov eax, 1
    xor ebx, ebx
    int 0x80
