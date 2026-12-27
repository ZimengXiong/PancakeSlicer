    vbroadcastss ymm0, xmm0
    SPLATD mm1, eax
    SPLATD mm2, ecx
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
    xor edx, edx
    mov r8d, [T + TC.nmed]
    lea r9d, [r8 - 5]
    mov r10d, [T + TC.med_start]
    cmp r9d, r10d
    cmovl r9d, r10d
.near:
    mov r10d, r9d
    sub r10d, edx
    jle .clear
%macro SAMPLE8 3
    vpsubd %2, ymm1, [rsi + rdx * 4 + %1]
    vpsubd ymm7, ymm2, [rdi + rdx * 4 + %1]
    vcvtdq2ps %2, %2
    vcvtdq2ps ymm7, ymm7
    vmulps %2, %2, %2
    vfmadd231ps %2, ymm7, ymm7
    vcmpps %3, %2, ymm0, 1
%endmacro
    SAMPLE8 0, ymm3, ymm5
    SAMPLE8 32, ymm4, ymm6
    SPLATD mm7, r10d
    vpcmpgtd ymm8, ymm7, [iota]
    vpcmpgtd ymm7, ymm7, [iota + 32]
    vandps ymm5, ymm5, ymm8
    vandps ymm6, ymm6, ymm7
    vorps ymm7, ymm5, ymm6
    vtestps ymm7, ymm7
    jnz .hit
