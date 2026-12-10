section .text
    global _start
_start:
    mov esi, msg          ; msg se define despues: referencia absoluta pendiente
    mov ecx, 5
    jmp _start
section .data
otro db 1, 2, 3
msg  db "Hola", 0
