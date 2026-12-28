%macro STEP4 2
    vcvtdq2pd ymm2, [T + STEP_X + 16 + rcx * 4 + %1]
    vcvtdq2pd ymm3, [T + STEP_Y + 16 + rcx * 4 + %1]
    vmulpd ymm2, ymm2, ymm2
    vfmadd231pd ymm2, ymm3, ymm3
    vsqrtpd %2, ymm2
%endmacro
    vxorpd xmm10, xmm10, xmm10
    vxorpd xmm11, xmm11, xmm11
    vxorpd xmm9, xmm9, xmm9
    vpxor xmm8, xmm8, xmm8
    vxorpd xmm7, xmm7, xmm7
    xor ecx, ecx
    cmp dword [T + TC.save + 40], 0
    jne .lengths_var
.lengths:
    STEP4 0, ymm0
    STEP4 16, ymm1
    mov eax, ebx
    sub eax, ecx
    SPLATD mm5, eax
    vpcmpgtd ymm5, ymm5, [iota]
    vpmovsxdq ymm4, xmm5
    vextracti128 xmm5, ymm5, 1
    vpmovsxdq ymm5, xmm5
    vandpd ymm2, ymm0, ymm4
    vandpd ymm3, ymm1, ymm5
    vaddpd ymm10, ymm10, ymm2
    vaddpd ymm11, ymm11, ymm3
    vmulpd ymm0, ymm2, ymm15
    vmulpd ymm1, ymm3, ymm15
    vpermpd ymm2, ymm0, 0x90
    vpermpd ymm3, ymm1, 0x93
    vpermpd ymm4, ymm0, 0xFF
    vblendpd ymm2, ymm2, ymm7, 1
    vblendpd ymm3, ymm3, ymm4, 1
    vaddpd ymm0, ymm0, ymm2
    vaddpd ymm1, ymm1, ymm3
    vperm2f128 ymm2, ymm7, ymm0, 0x20
    vperm2f128 ymm3, ymm0, ymm1, 0x21
    vaddpd ymm0, ymm0, ymm2
    vaddpd ymm1, ymm1, ymm3
    vaddpd ymm1, ymm1, ymm0
    vaddpd ymm0, ymm0, ymm9
    vaddpd ymm1, ymm1, ymm9
    vpermpd ymm9, ymm1, 0xFF
    vcvtpd2dq xmm0, ymm0
    vcvtpd2dq xmm1, ymm1
    vinserti128 ymm0, ymm0, xmm1, 1
    vperm2i128 ymm2, ymm8, ymm0, 0x21
    vpalignr ymm2, ymm0, ymm2, 12
    vpsubd ymm2, ymm0, ymm2
    vmovdqa ymm8, ymm0
    vmovdqu [r8 + rcx * 4], ymm2
    add ecx, 8
    cmp ecx, ebx
    jb .lengths
    jmp .lengths_done
.lengths_var:
    STEP4 0, ymm0
    STEP4 16, ymm1
    mov eax, ebx
    sub eax, ecx
    SPLATD mm5, eax
    vpcmpgtd ymm5, ymm5, [iota]
    vpmovsxdq ymm4, xmm5
    vextracti128 xmm5, ymm5, 1
    vpmovsxdq ymm5, xmm5
    vandpd ymm2, ymm0, ymm4
    vandpd ymm3, ymm1, ymm5
    vaddpd ymm10, ymm10, ymm2
    vaddpd ymm11, ymm11, ymm3
    vmulpd ymm0, ymm0, [rbp + rcx * 8]
    vmulpd ymm1, ymm1, [rbp + rcx * 8 + 32]
    vandpd ymm0, ymm0, ymm4
    vandpd ymm1, ymm1, ymm5
    vpermpd ymm2, ymm0, 0x90
    vpermpd ymm3, ymm1, 0x93
    vpermpd ymm4, ymm0, 0xFF
    vblendpd ymm2, ymm2, ymm7, 1
    vblendpd ymm3, ymm3, ymm4, 1
    vaddpd ymm0, ymm0, ymm2
    vaddpd ymm1, ymm1, ymm3
    vperm2f128 ymm2, ymm7, ymm0, 0x20
    vperm2f128 ymm3, ymm0, ymm1, 0x21
    vaddpd ymm0, ymm0, ymm2
    vaddpd ymm1, ymm1, ymm3
    vaddpd ymm1, ymm1, ymm0
    vaddpd ymm0, ymm0, ymm9
    vaddpd ymm1, ymm1, ymm9
    vpermpd ymm9, ymm1, 0xFF
    vcvtpd2dq xmm0, ymm0
    vcvtpd2dq xmm1, ymm1
    vinserti128 ymm0, ymm0, xmm1, 1
    vperm2i128 ymm2, ymm8, ymm0, 0x21
    vpalignr ymm2, ymm0, ymm2, 12
    vpsubd ymm2, ymm0, ymm2
    vmovdqa ymm8, ymm0
    vmovdqu [r8 + rcx * 4], ymm2
    add ecx, 8
    cmp ecx, ebx
    jb .lengths_var
.lengths_done:
    vroundsd xmm9, xmm9, xmm9, 8
