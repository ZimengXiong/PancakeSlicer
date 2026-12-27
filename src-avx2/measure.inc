    vxorpd xmm7, xmm7, xmm7
    vxorpd xmm8, xmm8, xmm8
.segment:
    SPLATD mm5, esi
    vpcmpgtd ymm5, ymm5, [iota]
%macro LENGTH4 4
    vmovdqu xmm2, [%1 + %3 + 4]
    vmovdqu xmm3, [%2 + %3 + 4]
    vpsubd xmm2, xmm2, [%1 + %3]
    vpsubd xmm3, xmm3, [%2 + %3]
    vcvtdq2pd ymm2, xmm2
    vcvtdq2pd ymm3, xmm3
    vmulpd ymm2, ymm2, ymm2
    vfmadd231pd ymm2, ymm3, ymm3
    vsqrtpd %4, ymm2
%endmacro
    LENGTH4 r11, rbx, rdx * 4, ymm0
    LENGTH4 r11, rbx, rdx * 4 + 16, ymm1
    vpmovsxdq ymm4, xmm5
    vextracti128 xmm5, ymm5, 1
    vpmovsxdq ymm5, xmm5
    vandpd ymm0, ymm0, ymm4
    vandpd ymm1, ymm1, ymm5
    vaddpd ymm7, ymm7, ymm0
    vaddpd ymm8, ymm8, ymm1
    add edx, 8
    sub esi, 8
    jg .segment
    vaddpd ymm0, ymm7, ymm8
