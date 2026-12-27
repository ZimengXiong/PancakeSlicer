%macro SINE 1
    vbroadcastsd ymm6, [inv_two_pi]
    vmulpd ymm3, %1, ymm6
    vroundpd ymm3, ymm3, 8
    vbroadcastsd ymm6, [two_pi]
    vfnmadd231pd %1, ymm3, ymm6
    vandpd ymm4, %1, ymm15
    vandnpd %1, ymm15, %1
    vsubpd ymm3, ymm13, %1
    vminpd %1, %1, ymm3
    vmulpd ymm3, %1, %1
    vbroadcastsd ymm5, [sin_coeff + 48]
%assign c 5
%rep 6
    vbroadcastsd ymm6, [sin_coeff + c * 8]
    vfmadd213pd ymm5, ymm3, ymm6
%assign c c - 1
%endrep
    vmulpd %1, %1, ymm5
    vxorpd %1, %1, ymm4
%endmacro

%macro ARCSINE 1
    vandpd ymm4, %1, ymm15
    vandnpd %1, ymm15, %1
    vminpd %1, %1, ymm12
    vcmppd ymm7, %1, ymm11, GT
    vmulpd ymm3, %1, %1
    vsubpd ymm5, ymm12, %1
    vmulpd ymm5, ymm5, ymm11
    vblendvpd ymm3, ymm3, ymm5, ymm7
    vsqrtpd ymm5, ymm3
    vblendvpd %1, %1, ymm5, ymm7
    vbroadcastsd ymm5, [asin_coeff + 64]
%assign c 7
%rep 8
    vbroadcastsd ymm6, [asin_coeff + c * 8]
    vfmadd213pd ymm5, ymm3, ymm6
%assign c c - 1
%endrep
    vmulpd %1, %1, ymm5
    vaddpd ymm5, %1, %1
    vsubpd ymm5, ymm14, ymm5
    vblendvpd %1, %1, ymm5, ymm7
    vxorpd %1, %1, ymm4
%endmacro

wave_table:
    vbroadcastsd ymm15, [sign_both]
    vbroadcastsd ymm14, [pi2]
    vbroadcastsd ymm13, [pi]
    vbroadcastsd ymm12, [one]
    vbroadcastsd ymm11, [half]
    vbroadcastsd ymm10, [T + TC.wave_c]
    vbroadcastsd ymm9, [T + TC.wave_s]
    vxorpd ymm8, ymm8, ymm8
    cmp dword [T + TC.wave_axis], 3
    je .horizontal
    vmovapd ymm8, ymm14
    vmovapd ymm0, ymm10
    vxorpd ymm10, ymm9, ymm15
    vmovapd ymm9, ymm0
.horizontal:
    vandpd ymm3, ymm10, ymm15
    vxorpd ymm3, ymm3, ymm15
    vmovupd [T + SCRATCH], ymm3
    vmulpd ymm10, ymm10, ymm10
    vcvtsi2sd xmm2, xmm2, dword [T + TC.wave_pitch]
    vdivsd xmm2, xmm2, [pi]
    vbroadcastsd ymm2, xmm2
    vmovupd [T + SCRATCH + 32], ymm2
    vbroadcastsd ymm1, [sample_pitch]
    vdivpd ymm1, ymm1, ymm2
    vmovupd [T + SCRATCH + 64], ymm1
    xor ecx, ecx
.block:
    mov eax, [T + TC.jbase]
    add eax, ecx
    vmovd xmm0, eax
    vpbroadcastd xmm0, xmm0
    vpaddd xmm0, xmm0, [iota]
    vcvtdq2pd ymm0, xmm0
    vmulpd ymm0, ymm0, [T + SCRATCH + 64]
    vaddpd ymm1, ymm0, ymm14
    SINE ymm0
    SINE ymm1
    cmp dword [T + TC.wave_axis], 3
    je .solve
    vmovapd ymm2, ymm0
    vmovapd ymm0, ymm1
    vmovapd ymm1, ymm2
.solve:
    vmovapd ymm2, ymm10
    vfmadd231pd ymm2, ymm0, ymm0
    vsqrtpd ymm2, ymm2
    vdivpd ymm2, ymm12, ymm2
    vmulpd ymm0, ymm0, ymm2
    vmulpd ymm1, ymm1, ymm2
    vmulpd ymm1, ymm1, ymm9
    vxorpd ymm0, ymm0, [T + SCRATCH]
    vxorpd ymm1, ymm1, [T + SCRATCH]
    ARCSINE ymm0
    ARCSINE ymm1
    vaddpd ymm0, ymm0, ymm8
    vaddpd ymm2, ymm0, ymm1
    vsubpd ymm0, ymm0, ymm1
    vmulpd ymm2, ymm2, [T + SCRATCH + 32]
    vmulpd ymm0, ymm0, [T + SCRATCH + 32]
    vcvtpd2dq xmm2, ymm2
    vcvtpd2dq xmm0, ymm0
    vmovdqu [T + WAVE_A + rcx * 4], xmm2
    vmovdqu [T + WAVE_B + rcx * 4], xmm0
    add ecx, 4
    cmp ecx, [T + TC.nlines]
    jb .block
    ret
