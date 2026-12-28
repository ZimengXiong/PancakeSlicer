    vmovdqu xmm0, [r8 + rcx * 4 + 4]
    vmovdqu xmm1, [r9 + rcx * 4 + 4]
    vpsubd xmm0, xmm0, [r8 + rcx * 4]
    vpsubd xmm1, xmm1, [r9 + rcx * 4]
    vcvtdq2pd ymm0, xmm0
    vcvtdq2pd ymm1, xmm1
    vmulpd ymm2, ymm0, ymm0
    vfmadd231pd ymm2, ymm1, ymm1
    vsqrtpd ymm2, ymm2
    vdivpd ymm3, ymm15, ymm2
    vmulpd ymm0, ymm0, ymm3
    vmulpd ymm1, ymm1, ymm3
    vmovupd [rdi + rcx * 8], ymm0
    vmovupd [rbp + rcx * 8], ymm1
    vmovupd [r14 + rcx * 8], ymm2
    vminpd ymm4, ymm4, ymm2
    vcvtpd2ps xmm0, ymm0
    vcvtpd2ps xmm1, ymm1
    vcvtpd2ps xmm2, ymm2
    lea rax, [T + FX]
    vmovups [rax + rcx * 4], xmm0
    lea rax, [T + FY]
    vmovups [rax + rcx * 4], xmm1
    lea rax, [T + FL]
    vmovups [rax + rcx * 4], xmm2
    add ecx, 4
