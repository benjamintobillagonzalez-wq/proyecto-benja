BITS 32
mov eax, [ebx]
mov eax, [ebx+4]
mov eax, [ebx-4]
mov eax, [ebx+200]
mov eax, [ebp]
mov [esi], eax
mov [edi+8], bl
mov al, bl
mov al, 5
cmp eax, ebx
inc esi
dec ecx
push eax
pop ebx
push 10
mov eax, -1
nop
