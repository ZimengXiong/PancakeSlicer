%macro FOLD_FOUR 5
    vunpcklps ymm4, ymm%1, ymm%2
    vunpckhps ymm5, ymm%1, ymm%2
    vunpcklps ymm6, ymm%3, ymm%4
    vunpckhps ymm7, ymm%3, ymm%4
    %5 ymm4, ymm4, ymm5
    %5 ymm6, ymm6, ymm7
    vunpcklpd ymm5, ymm4, ymm6
    vunpckhpd ymm7, ymm4, ymm6
    %5 ymm5, ymm5, ymm7
    vextractf128 xmm4, ymm5, 1
    %5 xmm4, xmm4, xmm5
%endmacro

%macro FIT_ROW 3
    vmovups ymm4, [T + %1 + rcx * 4]
    vmovups ymm5, [T + %1 + rcx * 4 + 32]
    vblendvps ymm6, ymm2, ymm4, ymm0
    vblendvps ymm7, ymm2, ymm5, ymm1
    vblendvps ymm4, ymm3, ymm4, ymm0
    vblendvps ymm5, ymm3, ymm5, ymm1
    vminps ymm%2, ymm6, ymm7
    vmaxps ymm%3, ymm4, ymm5
%endmacro

fit_block:
    mov ecx, eax
    shl ecx, 4
    vbroadcastss ymm2, [far_away]
    vbroadcastss ymm3, [far_back]
    vmovups ymm0, [T + NS_X0 + rcx * 4]
    vmovups ymm1, [T + NS_X0 + rcx * 4 + 32]
    vcmpps ymm0, ymm0, ymm2, 1
    vcmpps ymm1, ymm1, ymm2, 1
    FIT_ROW NS_X0, 8, 12
    FIT_ROW NS_Y0, 9, 13
    FIT_ROW NS_X1, 10, 14
    FIT_ROW NS_Y1, 11, 15
    FOLD_FOUR 8, 9, 10, 11, vminps
    PUT_CORNERS 4, 0
    FOLD_FOUR 12, 13, 14, 15, vmaxps
    PUT_CORNERS 4, 4
    ret

%macro TRY_HALF 3
    vsubps ymm4, ymm0, [T + NS_X0 + rax * 4 + %1]
    vsubps ymm5, ymm1, [T + NS_Y0 + rax * 4 + %1]
    vsubps ymm6, ymm0, [T + NS_X1 + rax * 4 + %1]
    vsubps ymm7, ymm1, [T + NS_Y1 + rax * 4 + %1]
    vmulps ymm4, ymm4, ymm4
    vmulps ymm6, ymm6, ymm6
    vfmadd231ps ymm4, ymm5, ymm5
    vfmadd231ps ymm6, ymm7, ymm7
    vminps ymm4, ymm4, ymm6
    vmovdqu ymm5, [T + NN_KEY + rax * 4 + %1]
    vpminud ymm6, ymm5, %3
    vcmpps ymm7, ymm4, %2, 0
    vblendvps %3, %3, ymm6, ymm7
    vcmpps ymm7, ymm4, %2, 1
    vblendvps %2, %2, ymm4, ymm7
    vblendvps %3, %3, ymm5, ymm7
%endmacro

%macro TRY_PATHS 0
    shl eax, 4
    TRY_HALF 0, ymm2, ymm3
    TRY_HALF 32, ymm12, ymm13
    vminps ymm4, ymm2, ymm12
    vextractf128 xmm5, ymm4, 1
    vminps xmm4, xmm4, xmm5
    vshufps xmm5, xmm4, xmm4, 0x4E
    vminps xmm4, xmm4, xmm5
    vshufps xmm5, xmm4, xmm4, 0xB1
    vminss xmm11, xmm4, xmm5
%endmacro

near_path:
    vcvtsi2ss xmm0, FP_SRC, dword [T + TC.posx]
    vcvtsi2ss xmm1, FP_SRC, dword [T + TC.posy]
    vbroadcastss ymm0, xmm0
    vbroadcastss ymm1, xmm1
    vbroadcastss ymm2, [plus_inf]
    vmovaps ymm12, ymm2
    vpcmpeqd ymm3, ymm3, ymm3
    vmovdqa ymm13, ymm3
    mov r9d, [T + TC.nn_blocks]
    mov eax, [T + TC.nn_spot]
    mov ecx, [far_away]
.empty:
    cmp [T + NN_BOX + rax * 4], ecx
    jne .start
    inc eax
    cmp eax, r9d
    jb .empty
    xor eax, eax
    jmp .empty
.start:
    mov r10d, eax
    TRY_PATHS
    vxorps xmm10, xmm10, xmm10
    xor r8d, r8d
.bounds:
    vsubps ymm4, ymm0, [T + NN_BOX + 4 * NN_ROW + r8 * 4]
    vsubps ymm5, ymm1, [T + NN_BOX + 5 * NN_ROW + r8 * 4]
    vsubps ymm6, ymm0, [T + NN_BOX + 6 * NN_ROW + r8 * 4]
    vsubps ymm7, ymm1, [T + NN_BOX + 7 * NN_ROW + r8 * 4]
    vmaxps ymm4, ymm4, ymm10
    vmaxps ymm5, ymm5, ymm10
    vmaxps ymm6, ymm6, ymm10
    vmaxps ymm7, ymm7, ymm10
    vmovups ymm8, [T + NN_BOX + r8 * 4]
    vmovups ymm9, [T + NN_BOX + NN_ROW + r8 * 4]
    vsubps ymm8, ymm8, ymm0
    vsubps ymm9, ymm9, ymm1
    vmaxps ymm4, ymm4, ymm8
    vmaxps ymm5, ymm5, ymm9
    vmovups ymm8, [T + NN_BOX + 2 * NN_ROW + r8 * 4]
    vmovups ymm9, [T + NN_BOX + 3 * NN_ROW + r8 * 4]
    vsubps ymm8, ymm8, ymm0
    vsubps ymm9, ymm9, ymm1
    vmaxps ymm6, ymm6, ymm8
    vmaxps ymm7, ymm7, ymm9
    vmulps ymm4, ymm4, ymm4
    vmulps ymm6, ymm6, ymm6
    vfmadd231ps ymm4, ymm5, ymm5
    vfmadd231ps ymm6, ymm7, ymm7
    vminps ymm8, ymm4, ymm6
    vbroadcastss ymm9, xmm11
    vcmpps ymm9, ymm8, ymm9, 2
    vmovmskps edx, ymm9
    test edx, edx
    jnz .promising
.bounds_next:
    add r8d, 8
    cmp r8d, r9d
    jb .bounds
    vbroadcastss ymm4, xmm11
    vcmpps ymm5, ymm2, ymm4, 4
    vcmpps ymm6, ymm12, ymm4, 4
    vorps ymm3, ymm3, ymm5
    vorps ymm13, ymm13, ymm6
    vpminud ymm4, ymm3, ymm13
    vextracti128 xmm5, ymm4, 1
    vpminud xmm4, xmm4, xmm5
    vpshufd xmm5, xmm4, 0x4E
    vpminud xmm4, xmm4, xmm5
    vpshufd xmm5, xmm4, 0xB1
    vpminud xmm4, xmm4, xmm5
    vmovd eax, xmm4
    ret
.promising:
    vmovups [T + SCRATCH + 3072], ymm8
.block:
    tzcnt ecx, edx
    blsr edx, edx
    lea eax, [r8 + rcx]
    cmp eax, r10d
    je .skip
    vucomiss xmm11, [T + SCRATCH + 3072 + rcx * 4]
    jb .skip
    TRY_PATHS
.skip:
    test edx, edx
    jnz .block
    jmp .bounds_next
