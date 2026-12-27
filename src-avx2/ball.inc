%macro SEARCH_BOX 0
    lea edi, [rax + rdx]
    sub eax, edx
    SPLATD mm8, eax
    SPLATD mm10, edi
    lea edi, [rcx + rdx]
    sub ecx, edx
    SPLATD mm9, ecx
    SPLATD mm11, edi
%endmacro
%macro BALL_SETUP 0
    mov [T + SCRATCH + 128], eax
    mov [T + SCRATCH + 132], ecx
    vcvtsd2ss xmm12, xmm5, xmm5
    vcvtsd2ss xmm13, xmm1, xmm1
    vbroadcastss ymm12, xmm12
    vbroadcastss ymm13, xmm13
    vmovsd xmm6, [T + TC.md_rmax]
    vcvtsd2ss xmm14, xmm6, xmm6
    vbroadcastss ymm14, xmm14
    vmovss xmm15, [one_s]
%endmacro
%macro BALL_BOX 0
    vfmadd231sd xmm3, xmm6, xmm5
    vfmadd231sd xmm4, xmm6, xmm1
    vcvtsd2si eax, xmm3
    vcvtsd2si ecx, xmm4
    vcvtsd2si edx, xmm6
    lea edi, [rax + rdx]
    sub eax, edx
    mov [T + SCRATCH + 160], eax
    mov [T + SCRATCH + 164], edi
    SPLATD mm8, eax
    SPLATD mm10, edi
    lea edi, [rcx + rdx]
    sub ecx, edx
    mov [T + SCRATCH + 168], ecx
    mov [T + SCRATCH + 172], edi
    SPLATD mm9, ecx
    SPLATD mm11, edi
    vmovdqa [T + SCRATCH], ymm8
    vmovdqa [T + SCRATCH + 32], ymm9
    vmovdqa [T + SCRATCH + 64], ymm10
    vmovdqa [T + SCRATCH + 96], ymm11
%endmacro
%macro TRY_BLOCK 1
%if %1
    mov eax, [T + TC.nnear]
    sub eax, edx
    mov esi, 8
    cmp eax, esi
    cmova eax, esi
    mov esi, 0xFF
    bzhi esi, esi, eax
%else
    mov esi, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
%endif
%%half:
    vpbroadcastd ymm0, [T + SCRATCH + 128]
    vpbroadcastd ymm1, [T + SCRATCH + 132]
    vpsubd ymm0, ymm0, [r8 + rdx * 4]
    vpsubd ymm1, ymm1, [r9 + rdx * 4]
    vcvtdq2ps ymm0, ymm0
    vcvtdq2ps ymm1, ymm1
    vmovups ymm2, [r10 + rdx * 4]
    vmovups ymm3, [r11 + rdx * 4]
    vmulps ymm4, ymm2, ymm1
    vfnmadd231ps ymm4, ymm3, ymm0
    vmulps ymm5, ymm13, ymm2
    vfnmadd231ps ymm5, ymm12, ymm3
    vbroadcastss ymm11, [one_s]
    vsubps ymm6, ymm11, ymm5
    vdivps ymm6, ymm4, ymm6
    vmovaps ymm7, ymm0
    vfmadd231ps ymm7, ymm6, ymm12
    vmovaps ymm8, ymm1
    vfmadd231ps ymm8, ymm6, ymm13
    vmulps ymm7, ymm7, ymm2
    vfmadd231ps ymm7, ymm8, ymm3
    vcmpps ymm4, ymm4, ymm11, 14
    vbroadcastss ymm2, [half_s]
    vcmpps ymm2, ymm5, ymm2, 1
    vandps ymm4, ymm4, ymm2
    vxorps xmm3, xmm3, xmm3
    vcmpps ymm2, ymm7, ymm3, 13
    vandps ymm4, ymm4, ymm2
    vcmpps ymm2, ymm7, [rdi + rdx * 4], 2
    vandps ymm4, ymm4, ymm2
    vmulps ymm9, ymm0, ymm12
    vfmadd231ps ymm9, ymm1, ymm13
    vsubps ymm9, ymm3, ymm9
    vmulps ymm10, ymm0, ymm0
    vfmadd231ps ymm10, ymm1, ymm1
    vaddps ymm7, ymm9, ymm9
    vmulps ymm8, ymm7, ymm7
    vcmpps ymm2, ymm9, ymm11, 14
    vcmpps ymm8, ymm8, ymm10, 14
    vandps ymm2, ymm2, ymm8
    vdivps ymm10, ymm10, ymm7
    vbroadcastss ymm3, [plus_inf]
    vblendvps ymm6, ymm3, ymm6, ymm4
    vcmpps ymm4, ymm10, ymm6, 1
    vandps ymm2, ymm2, ymm4
    vblendvps ymm6, ymm6, ymm10, ymm2
    vcmpps ymm4, ymm6, ymm14, 1
    vmovmskps eax, ymm4
    test eax, esi
    jz %%next
    SPLATD mm0, esi
    vpand ymm0, ymm0, [lane_bits]
    vpxor xmm1, xmm1, xmm1
    vpcmpgtd ymm0, ymm0, ymm1
    vblendvps ymm6, ymm3, ymm6, ymm0
    vextractf128 xmm7, ymm6, 1
    vminps xmm7, xmm7, xmm6
    vpermilps xmm8, xmm7, 0x4E
    vminps xmm7, xmm7, xmm8
    vpermilps xmm8, xmm7, 0xB1
    vminss xmm7, xmm7, xmm8
    vbroadcastss ymm14, xmm7
    vcmpps ymm4, ymm6, ymm14, 0
    vmovmskps r8d, ymm4
    tzcnt r8d, r8d
    vmovd xmm0, r8d
    vpermd ymm15, ymm0, ymm5
    vpermd ymm2, ymm0, ymm2
    vmovd r9d, xmm2
    test r9d, r9d
    jz %%edge
    vpermd ymm9, ymm0, ymm9
    vdivss xmm9, xmm9, xmm14
    vsubss xmm15, xmm11, xmm9
    mov r8d, -1
    jmp %%contact
%%edge:
    add r8d, edx
%if %1
    mov r8d, [T + NEAR_ID + r8 * 4]
%endif
%%contact:
    mov [T + TC.contact], r8d
%if %1
    lea r8, [T + NEAR_X]
    lea r9, [T + NEAR_Y]
%else
    mov r8, [T + TC.src]
    mov r9, [r8 + SET.y]
    mov r8, [r8 + SET.x]
%endif
%%next:
    add edx, 8
    shr esi, 8
    jnz %%half
%endmacro
%macro SWEEP_CONSTANTS 0
    mov [T + SCRATCH + 128], eax
    mov [T + SCRATCH + 132], ecx
    vbroadcastss ymm12, [r10 + r12 * 4]
    vbroadcastss ymm13, [r11 + r12 * 4]
    vbroadcastss ymm14, [T + SCRATCH + 208]
    vaddps ymm15, ymm14, ymm14
    vxorps xmm11, xmm11, xmm11
%endmacro
%macro SWEEP_BLOCK 0
    mov esi, [rbx + rdx * 4 + B_MASK]
    mov eax, edx
    shl eax, 4
%%half:
    vpbroadcastd ymm2, [T + SCRATCH + 128]
    vpbroadcastd ymm3, [T + SCRATCH + 132]
    vmovdqu ymm0, [r8 + rax * 4]
    vmovdqu ymm1, [r9 + rax * 4]
    vpsubd ymm0, ymm0, ymm2
    vpsubd ymm1, ymm1, ymm3
    vcvtdq2ps ymm0, ymm0
    vcvtdq2ps ymm1, ymm1
    vmovups ymm2, [r10 + rax * 4]
    vmovups ymm3, [r11 + rax * 4]
    vmulps ymm4, ymm0, ymm12
    vfmadd231ps ymm4, ymm1, ymm13
    vmulps ymm5, ymm1, ymm12
    vfnmadd231ps ymm5, ymm0, ymm13
    vmulps ymm6, ymm2, ymm12
    vfmadd231ps ymm6, ymm3, ymm13
    vmulps ymm7, ymm3, ymm12
    vfnmadd231ps ymm7, ymm2, ymm13
    vmovaps ymm8, ymm4
    vfmadd231ps ymm8, ymm6, [rdi + rax * 4]
    vmovaps ymm9, ymm5
    vfmadd231ps ymm9, ymm7, [rdi + rax * 4]
    vbroadcastss ymm2, [T + SCRATCH + 200]
    vbroadcastss ymm3, [T + SCRATCH + 204]
    vsubps ymm10, ymm4, ymm2
    vmulps ymm10, ymm7, ymm10
    vfnmadd231ps ymm10, ymm6, ymm5
    vsubps ymm1, ymm3, ymm2
    vmovaps ymm0, ymm10
    vfnmadd231ps ymm0, ymm7, ymm1
    vmaxps ymm1, ymm10, ymm0
    vminps ymm10, ymm10, ymm0
    vbroadcastss ymm0, [one_s]
    vsubps ymm0, ymm0, ymm6
    vmulps ymm0, ymm0, ymm14
    vcmpps ymm10, ymm10, ymm0, 1
    vcmpps ymm1, ymm1, ymm11, 14
    vandps ymm10, ymm10, ymm1
    vbroadcastss ymm7, [half_s]
    vcmpps ymm6, ymm6, ymm7, 1
    vandps ymm10, ymm10, ymm6
    vmaxps ymm0, ymm5, ymm9
    vminps ymm9, ymm5, ymm9
    vcmpps ymm0, ymm0, ymm11, 14
    vcmpps ymm9, ymm9, ymm15, 1
    vandps ymm10, ymm10, ymm0
    vandps ymm10, ymm10, ymm9
    vmaxps ymm0, ymm4, ymm8
    vminps ymm8, ymm4, ymm8
    vsubps ymm1, ymm2, ymm14
    vaddps ymm6, ymm3, ymm14
    vcmpps ymm0, ymm0, ymm1, 14
    vcmpps ymm8, ymm8, ymm6, 1
    vandps ymm10, ymm10, ymm0
    vandps ymm10, ymm10, ymm8
    vsubps ymm2, ymm2, ymm4
    vsubps ymm3, ymm4, ymm3
    vmaxps ymm2, ymm2, ymm3
    vmaxps ymm2, ymm2, ymm11
    vmulps ymm2, ymm2, ymm2
    vfmadd231ps ymm2, ymm5, ymm5
    vmulps ymm3, ymm5, ymm15
    vcmpps ymm2, ymm2, ymm3, 1
    vcmpps ymm5, ymm5, ymm7, 14
    vandps ymm2, ymm2, ymm5
    vorps ymm10, ymm10, ymm2
    vmovmskps r13d, ymm10
    and r13d, esi
    and r13d, 0xFF
    jz %%half_next
    mov r14d, [T + TC.nnear]
    cmp r14d, NEAR_MAX - 16
    ja %%full
    lea r9, [pack8]
    vpmovzxbd ymm0, [r9 + r13 * 8]
    mov r9, [T + TC.src]
    mov r9, [r9 + SET.y]
    SPLATD mm4, eax
    vpaddd ymm4, ymm4, [iota]
    vpermd ymm4, ymm0, ymm4
    vpermd ymm1, ymm0, [r8 + rax * 4]
    vpermd ymm2, ymm0, [r9 + rax * 4]
    vpermd ymm3, ymm0, [r10 + rax * 4]
    vpermd ymm5, ymm0, [r11 + rax * 4]
    vpermd ymm6, ymm0, [rdi + rax * 4]
    vmovdqu [T + NEAR_ID + r14 * 4], ymm4
    vmovdqu [T + NEAR_X + r14 * 4], ymm1
    vmovdqu [T + NEAR_Y + r14 * 4], ymm2
    vmovdqu [T + NEAR_FX + r14 * 4], ymm3
    vmovdqu [T + NEAR_FY + r14 * 4], ymm5
    vmovdqu [T + NEAR_FL + r14 * 4], ymm6
    popcnt r13d, r13d
    add r14d, r13d
    mov [T + TC.nnear], r14d
%%half_next:
    add eax, 8
    shr esi, 8
    jnz %%half
    jmp %%none
%%full:
    mov dword [T + TC.near_full], 1
%%none:
%endmacro
