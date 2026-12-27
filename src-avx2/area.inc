    vpbroadcastd xmm8, [r8 + rdi * 4]
    vpbroadcastd xmm9, [r9 + rdi * 4]
    vxorpd xmm6, xmm6, xmm6
    vxorpd xmm7, xmm7, xmm7
    mov esi, edi
.area:
    mov eax, edx
    sub eax, esi
    SPLATD mm5, eax
    vpcmpgtd ymm5, ymm5, [iota]
%macro AREA4 2
    vmovdqu xmm0, [r8 + rsi * 4 + %1]
    vmovdqu xmm1, [r9 + rsi * 4 + %1]
    vmovdqu xmm2, [r8 + rsi * 4 + %1 + 4]
    vmovdqu xmm3, [r9 + rsi * 4 + %1 + 4]
    vpsubd xmm0, xmm0, xmm8
    vpsubd xmm1, xmm1, xmm9
    vpsubd xmm2, xmm2, xmm8
    vpsubd xmm3, xmm3, xmm9
    vcvtdq2pd ymm0, xmm0
    vcvtdq2pd ymm1, xmm1
    vcvtdq2pd ymm2, xmm2
    vcvtdq2pd ymm3, xmm3
    vmulpd ymm0, ymm0, ymm3
    vfnmadd231pd ymm0, ymm1, ymm2
    vpmovsxdq ymm4, xmm5
    vandpd ymm0, ymm0, ymm4
    vaddpd %2, %2, ymm0
%endmacro
    AREA4 0, ymm6
    vextracti128 xmm5, ymm5, 1
    AREA4 16, ymm7
    add esi, 8
    cmp esi, edx
    jb .area
    vaddpd ymm0, ymm6, ymm7
    vextractf128 xmm1, ymm0, 1
    vaddpd xmm0, xmm0, xmm1
    vhaddpd xmm0, xmm0, xmm0
    vandpd xmm0, xmm0, [abs_mask]
    vucomisd xmm0, [T + TC.min_area]
