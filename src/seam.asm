nearest_vertex:
    cmp r13d, ROLE_INNER
    jbe .wall
    cmp r13d, ROLE_OVERHANG
    jne .done
.wall:
    vxorps xmm0, xmm0, xmm0
    vucomiss xmm12, xmm0
    je .done
    mov ecx, r12d
    dec ecx
    mov eax, [r8]
    cmp eax, [r8 + rcx * 4]
    jne .done
    mov eax, [r9]
    cmp eax, [r9 + rcx * 4]
    jne .done
    mov rbx, -1
    xor ebp, ebp
.scan:
    dec ecx
    mov eax, [r8 + rcx * 4]
    sub eax, [T + TC.posx]
    movsxd rax, eax
    imul rax, rax
    mov edx, [r9 + rcx * 4]
    sub edx, [T + TC.posy]
    movsxd rdx, edx
    imul rdx, rdx
    add rax, rdx
    cmp rax, rbx
    cmovb rbx, rax
    cmovb ebp, ecx
    test ecx, ecx
    jnz .scan
    xor edx, edx
    test ebp, ebp
    jz .done
    lea ebx, [r12 - 1]
.copy:
    lea eax, [rsi + rbp]
    mov al, [T + PV_ROLE + rax]
    mov [T + MD_W + rcx], al
    mov eax, [r8 + rbp * 4]
    mov [T + MD_X + rcx * 4], eax
    mov eax, [r9 + rbp * 4]
    mov [T + MD_Y + rcx * 4], eax
    inc ebp
    cmp ebp, ebx
    cmove ebp, edx
    inc ecx
    cmp ecx, r12d
    jb .copy
    lea r8, [T + MD_X]
    lea r9, [T + MD_Y]
.done:
    ret
