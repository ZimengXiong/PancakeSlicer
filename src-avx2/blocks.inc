    vpbroadcastd ymm14, [int_max]
    vpbroadcastd ymm15, [int_min]
    vpxor xmm13, xmm13, xmm13
    mov rdi, rbx
    add ecx, 15
    shr ecx, 4
    add ecx, ecx
.fill:
    vmovdqa [rdi + B_X0], ymm14
    vmovdqa [rdi + B_Y1], ymm15
    vmovdqa [rdi + B_MASK], ymm13
    add rdi, 32
    dec ecx
    jnz .fill
    xor ebp, ebp
.contour:
    cmp ebp, r12d
    jae .done
    mov edx, [r10 + rbp * 4]
    mov r13d, [r11 + rbp * 4]
    add r13d, edx
    inc ebp
.block:
    mov ecx, r13d
    sub ecx, edx
    mov eax, 16
    cmp ecx, eax
    cmova ecx, eax
    mov eax, 0xFFFF
    bzhi eax, eax, ecx
    mov edi, edx
    shr edi, 4
    mov [rbx + rdi * 4 + B_MASK], eax
    mov eax, [r9 + rdx * 4]
    mov [rbx + rdi * 4 + B_YS], eax
    lea eax, [rdx + rcx]
    mov esi, [r9 + rax * 4]
    mov [rbx + rdi * 4 + B_YE], esi
    SPLATD mm6, ecx
    vpcmpgtd ymm7, ymm6, [iota]
    vpcmpgtd ymm8, ymm6, [iota + 32]
%macro BLOCK_BOUNDS 3
    vpbroadcastd ymm0, [%1 + rax * 4]
    vpblendvb ymm1, ymm0, [%1 + rdx * 4], ymm7
    vpblendvb ymm2, ymm0, [%1 + rdx * 4 + 32], ymm8
    vpminsd ymm3, ymm1, ymm2
    vpmaxsd ymm4, ymm1, ymm2
    vpminsd ymm3, ymm3, ymm0
    vpmaxsd ymm4, ymm4, ymm0
    REDUCE_D mm3, mm5, vpminsd
    REDUCE_D mm4, mm5, vpmaxsd
    vmovd [rbx + rdi * 4 + %2], xmm3
    vmovd [rbx + rdi * 4 + %3], xmm4
%endmacro
    BLOCK_BOUNDS r8, B_X0, B_X1
    BLOCK_BOUNDS r9, B_Y0, B_Y1
