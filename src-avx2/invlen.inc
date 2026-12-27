    push rdx
    vmovq rax, xmm4
    mov rsi, rax
    shl rsi, 12
    jnz .interpolate
    bt rax, 52
    jnc .interpolate
    shr rax, 52
    shr eax, 1
    neg eax
    add eax, 1534
    shl rax, 52
    jmp .inv_ready
.interpolate:
    shr rax, 37
    mov esi, eax
    and esi, 511
    shr eax, 9
    mov edx, eax
    and edx, 127
    imul esi, [invlen_table + rdx * 8 + 4]
    mov edx, [invlen_table + rdx * 8]
    sub edx, esi
    shr edx, 9
    shr eax, 6
    dec eax
    shr eax, 1
    neg eax
    add eax, 1532
    shl eax, 16
    add eax, edx
    shl rax, 36
.inv_ready:
    vmovq xmm7, rax
    mov eax, ecx
    pop rdx
