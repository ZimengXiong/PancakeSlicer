    vpcmpeqd ymm0, ymm0, ymm0
    vmovdqa ymm1, ymm0
    SPLATD mm2, ecx
    vpaddd ymm2, ymm2, [iota]
    vpaddd ymm3, ymm2, [iota + 32]
    vpsubd ymm3, ymm3, [iota]
    vpbroadcastd ymm4, [int_sixteen]
    SPLATD mm5, r14d
    mov esi, 8
.scan:
%macro TALLER 4
    vmovdqu ymm6, [r9 + rcx * 4 + %1 + 4]
    vpsubd ymm6, ymm6, [r9 + rcx * 4 + %1]
    vpabsd ymm6, ymm6
    vpcmpgtd ymm7, ymm6, %2
    vpcmpgtd ymm8, ymm5, %3
    vpand ymm7, ymm7, ymm8
    vpblendvb %2, %2, ymm6, ymm7
    vpblendvb %4, %4, %3, ymm7
    vpaddd %3, %3, ymm4
%endmacro
    TALLER 0, ymm0, ymm2, ymm9
    TALLER 32, ymm1, ymm3, ymm10
    add ecx, 16
    dec esi
    jz .pick
    cmp ecx, r14d
    jb .scan
.pick:
    vpmaxsd ymm5, ymm0, ymm1
    REDUCE_D mm5, mm6, vpmaxsd
    vpbroadcastd ymm5, xmm5
    vpcmpeqd ymm0, ymm0, ymm5
    vmovmskps eax, ymm0
    test eax, eax
    jnz .index
    vpcmpeqd ymm1, ymm1, ymm5
    vmovmskps eax, ymm1
    vmovdqa ymm9, ymm10
.index:
    tzcnt eax, eax
    vmovd xmm0, eax
    vpermd ymm0, ymm0, ymm9
    vmovd eax, xmm0
