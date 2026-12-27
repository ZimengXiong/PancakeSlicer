    vpbroadcastd ymm0, [int_min]
    mov ecx, r13d
.high:
    mov eax, r14d
    sub eax, ecx
    SPLATD mm1, eax
    vpcmpgtd ymm1, ymm1, [iota]
    vpmaxsd ymm2, ymm0, [r9 + rcx * 4]
    vpblendvb ymm0, ymm0, ymm2, ymm1
    add ecx, 8
    cmp ecx, r14d
    jb .high
    REDUCE_D mm0, mm1, vpmaxsd
    vpbroadcastd ymm0, xmm0
    mov ecx, r13d
.find:
    vpcmpeqd ymm1, ymm0, [r9 + rcx * 4]
    vmovmskps eax, ymm1
    test eax, eax
    jnz .found
    add ecx, 8
    jmp .find
