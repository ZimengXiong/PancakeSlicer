    vbroadcastss ymm0, xmm0
    vbroadcastss ymm1, xmm1
    vbroadcastss ymm2, [plus_inf]
    vmovaps ymm3, ymm2
    SPLATD mm4, eax
    vpaddd ymm5, ymm4, [iota + 32]
    vpaddd ymm4, ymm4, [iota]
    vpbroadcastd ymm6, [int_sixteen]
.scan:
%macro FIND8 4
    vsubps ymm9, ymm0, [r8 + rax * 4 + %1]
    vsubps ymm10, ymm1, [r9 + rax * 4 + %1]
    vmulps ymm9, ymm9, ymm9
    vfmadd231ps ymm9, ymm10, ymm10
    vsubps ymm11, ymm0, [r10 + rax * 4 + %1]
    vsubps ymm12, ymm1, [r11 + rax * 4 + %1]
    vmulps ymm11, ymm11, ymm11
    vfmadd231ps ymm11, ymm12, ymm12
    vminps ymm9, ymm9, ymm11
    vcmpps ymm10, ymm9, %2, 1
    vminps %2, ymm9, %2
    vblendvps %4, %4, %3, ymm10
    vpaddd %3, %3, ymm6
%endmacro
    FIND8 0, ymm2, ymm4, ymm7
    FIND8 32, ymm3, ymm5, ymm8
    add eax, 16
    cmp eax, edx
    jb .scan
    vminps ymm0, ymm2, ymm3
    vextractf128 xmm1, ymm0, 1
    vminps xmm0, xmm0, xmm1
    vshufps xmm1, xmm0, xmm0, 0x4E
    vminps xmm0, xmm0, xmm1
    vshufps xmm1, xmm0, xmm0, 0xB1
    vminss xmm0, xmm0, xmm1
    vbroadcastss ymm1, xmm0
    vcmpps ymm2, ymm2, ymm1, 0
    vmovmskps eax, ymm2
    test eax, eax
    jnz .pick
    vcmpps ymm3, ymm3, ymm1, 0
    vmovmskps eax, ymm3
    vmovdqa ymm7, ymm8
.pick:
    tzcnt eax, eax
    vmovd xmm1, eax
    vpermd ymm1, ymm1, ymm7
    vmovd eax, xmm1
