winding:
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    lea r10, [T + RAW_BLOCKS]
    mov ecx, r13d
    sar ecx, 1
    SPLATD mm14, ecx
    mov ecx, r14d
    sar ecx, 1
    SPLATD mm15, ecx
    push rbx
    push rbp
    push r12
    xor edx, edx
    vmovd xmm13, r13d
    vpinsrd xmm13, xmm13, r14d, 1
    vcvtdq2pd xmm13, xmm13
    vxorpd xmm12, xmm12, xmm12
    mov ebp, r14d
    sar ebp, 1
    cmp dword [T + TC.banded], 0
    je .grouped
    BAND_BEGIN
    jmp .scan
.grouped:
    xor ebx, ebx
.groups:
    vmovdqu ymm0, [T + RAW_GROUPS + rbx * 4 + B_Y0]
    vmovdqu ymm1, [T + RAW_GROUPS + rbx * 4 + B_Y1]
    vpcmpgtd ymm0, ymm0, ymm15
    vpcmpgtd ymm1, ymm1, ymm15
    vpcmpgtd ymm2, ymm14, [T + RAW_GROUPS + rbx * 4 + B_X1]
    vpor ymm0, ymm0, ymm2
    vpandn ymm0, ymm0, ymm1
    vmovmskps esi, ymm0
    mov [T + SCRATCH + 600], ebx
    test esi, esi
    jz .groups_next
.group:
    tzcnt ecx, esi
    blsr esi, esi
    mov [T + SCRATCH + 604], esi
    add ecx, [T + SCRATCH + 600]
    shl ecx, 3
    lea ebx, [rcx + 8]
.scan:
    mov [T + SCRATCH + 608], ebx
    vmovdqu ymm0, [r10 + rcx * 4 + B_Y0]
    vmovdqu ymm1, [r10 + rcx * 4 + B_Y1]
    vpcmpgtd ymm0, ymm0, ymm15
    vpcmpgtd ymm1, ymm1, ymm15
    vpcmpgtd ymm2, ymm14, [r10 + rcx * 4 + B_X1]
    vpor ymm0, ymm0, ymm2
    vpandn ymm0, ymm0, ymm1
    vmovmskps esi, ymm0
    mov edi, ebx
    sub edi, ecx
    cmp edi, 8
    jae .whole
    bzhi esi, esi, edi
.whole:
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
    cmp dword [T + TC.banded], 0
    cmovne edi, r11d
    mov r11d, [T + RAW_BLOCKS + rdi * 4 + B_MASK]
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
    vmovq xmm0, [r8 + rbx * 4]
    vmovq xmm1, [r9 + rbx * 4]
    vcvtdq2pd xmm0, xmm0
    vcvtdq2pd xmm1, xmm1
    vunpckhpd xmm2, xmm0, xmm0
    vsubsd xmm2, xmm2, xmm0
    vunpckhpd xmm3, xmm1, xmm1
    vsubsd xmm3, xmm3, xmm1
    vaddsd xmm0, xmm0, xmm0
    vaddsd xmm1, xmm1, xmm1
    vsubsd xmm0, xmm13, xmm0
    vunpckhpd xmm4, xmm13, xmm13
    vsubsd xmm1, xmm4, xmm1
    vmulsd xmm2, xmm2, xmm1
    vfnmadd231sd xmm2, xmm3, xmm0
    inc ebx
    vucomisd xmm2, xmm12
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
    mov ebx, [T + SCRATCH + 608]
    add ecx, 8
    cmp ecx, ebx
    jb .scan
    cmp dword [T + TC.banded], 0
    jne .scanned
    mov esi, [T + SCRATCH + 604]
    test esi, esi
    jnz .group
.groups_next:
    mov ebx, [T + SCRATCH + 600]
    add ebx, 8
    cmp ebx, [T + TC.raw_groups]
    jb .groups
.scanned:
    pop r12
    pop rbp
    pop rbx
