    vbroadcastsd ymm12, [T + TC.cx]
    vbroadcastsd ymm13, [T + TC.cy]
    vcvtsd2si eax, [T + TC.cx]
    vcvtsd2si ecx, [T + TC.cy]
    vcvtsd2si edx, [tie_near]
    SEARCH_BOX
    vbroadcastsd ymm14, [tie_near]
    vmulpd ymm14, ymm14, ymm14
    vbroadcastsd ymm15, [one]
    vxorpd xmm7, xmm7, xmm7
    xor ecx, ecx
.scan:
    OVERLAP eax, rbx + rcx * 4, ymm8, ymm9, ymm10, ymm11, 255
    jz .scan_next
.block:
    tzcnt edx, eax
    blsr eax, eax
    add edx, ecx
    mov edi, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
.half:
    vcvtdq2pd ymm0, [r8 + rdx * 4]
    vcvtdq2pd ymm1, [r9 + rdx * 4]
    vcvtdq2pd ymm2, [r8 + rdx * 4 + 4]
    vcvtdq2pd ymm3, [r9 + rdx * 4 + 4]
    vsubpd ymm2, ymm2, ymm0
    vsubpd ymm3, ymm3, ymm1
    vsubpd ymm0, ymm12, ymm0
    vsubpd ymm1, ymm13, ymm1
    vmulpd ymm4, ymm0, ymm2
    vfmadd231pd ymm4, ymm1, ymm3
    vmulpd ymm5, ymm2, ymm2
    vfmadd231pd ymm5, ymm3, ymm3
    vdivpd ymm4, ymm4, ymm5
    vmaxpd ymm4, ymm4, ymm7
    vminpd ymm4, ymm4, ymm15
    vfnmadd231pd ymm0, ymm4, ymm2
    vfnmadd231pd ymm1, ymm4, ymm3
    vmulpd ymm0, ymm0, ymm0
    vfmadd231pd ymm0, ymm1, ymm1
    vcmppd ymm0, ymm0, ymm14, 1
    vmovmskpd esi, ymm0
    test esi, edi
    jnz .touching
    add edx, 4
    shr edi, 4
    jnz .half
    test eax, eax
    jnz .block
.scan_next:
    add ecx, 8
