winding:
    push rbx
    push rbp
    push r12
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    lea r10, [T + RAW_BLOCKS]
    mov ecx, r13d
    sar ecx, 1
    SPLATD mm14, ecx
    mov ebp, r14d
    sar ebp, 1
    SPLATD mm15, ebp
    xor edx, edx
    xor ecx, ecx
.scan:
    vmovdqa ymm0, [r10 + rcx * 4 + B_Y0]
    vmovdqa ymm1, [r10 + rcx * 4 + B_Y1]
    vpcmpgtd ymm0, ymm0, ymm15
    vpcmpgtd ymm1, ymm1, ymm15
    vpcmpgtd ymm2, ymm14, [r10 + rcx * 4 + B_X1]
    vpor ymm0, ymm0, ymm2
    vpandn ymm0, ymm0, ymm1
    vmovmskps esi, ymm0
    test esi, esi
    jz .scan_next
.block:
    tzcnt edi, esi
    blsr esi, esi
    add edi, ecx
    mov ebx, [r10 + rdi * 4 + B_X0]
    add ebx, ebx
    cmp ebx, r13d
    jle .straddle
    cmp ebp, [r10 + rdi * 4 + B_YE]
    setl bl
    movzx ebx, bl
    add edx, ebx
    cmp ebp, [r10 + rdi * 4 + B_YS]
    setl bl
    sub edx, ebx
    jmp .block_next
.straddle:
    mov r11d, [r10 + rdi * 4 + B_MASK]
    shl edi, 4
    mov ebx, eax
    sub ebx, edi
    cmp ebx, 16
    jae .half
    btr r11d, ebx
.half:
    vmovdqu ymm0, [r9 + rdi * 4]
    vmovdqu ymm1, [r9 + rdi * 4 + 4]
    vpcmpgtd ymm0, ymm0, ymm15
    vpcmpgtd ymm1, ymm1, ymm15
    vpxor ymm0, ymm0, ymm1
    vmovmskps r12d, ymm0
    and r12d, r11d
    jz .next
.edge:
    tzcnt ebx, r12d
    blsr r12d, r12d
    add ebx, edi
    LOADPT xmm0, r8, r9, rbx
    inc ebx
    LOADPT xmm1, r8, r9, rbx
    vsubpd xmm1, xmm1, xmm0
    vmovd xmm2, r13d
    vpinsrd xmm2, xmm2, r14d, 1
    vcvtdq2pd xmm2, xmm2
    vaddpd xmm0, xmm0, xmm0
    vsubpd xmm2, xmm2, xmm0
    vshufpd xmm2, xmm2, xmm2, 1
    vmulpd xmm1, xmm1, xmm2
    vhsubpd xmm1, xmm1, xmm1
    vxorpd xmm2, xmm2, xmm2
    vucomisd xmm1, xmm2
    ja .up
    je .edge_next
    cmp ebp, [r9 + rbx * 4]
    jl .edge_next
    dec edx
    jmp .edge_next
.up:
    cmp ebp, [r9 + rbx * 4]
    jge .edge_next
    inc edx
.edge_next:
    test r12d, r12d
    jnz .edge
.next:
    add edi, 8
    shr r11d, 8
    jnz .half
.block_next:
    test esi, esi
    jnz .block
.scan_next:
    add ecx, 8
    cmp ecx, [T + TC.nblocks]
    jb .scan
    pop r12
    pop rbp
    pop rbx
