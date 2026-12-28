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

%macro WAVE_CONSTANTS 0
    mov eax, [T + TC.wave_pitch]
    add eax, eax
    vcvtsi2sd xmm0, xmm0, eax
    vmovsd xmm1, [one]
    vdivsd xmm0, xmm1, xmm0
    vbroadcastsd ymm15, xmm0
    vbroadcastsd ymm14, [count_slack]
    vpbroadcastd xmm7, [int_one]
    vpmovzxdq ymm13, xmm7
    vpxor xmm12, xmm12, xmm12
%endmacro
%macro WAVES_INSIDE 0
    mov rax, [T + TC.wave_even]
    vpbroadcastd xmm8, [rax + rbx * 4]
    vpbroadcastd xmm0, [T + TC.wave_shift]
    vpaddd xmm8, xmm8, xmm0
    mov rax, [T + TC.wave_odd]
    vpbroadcastd xmm9, [rax + rbx * 4]
    vpbroadcastd xmm0, [T + TC.wave_shift + 4]
    vpaddd xmm9, xmm9, xmm0
    vpxor xmm10, xmm10, xmm10
    vpxor xmm11, xmm11, xmm11
%%chunk:
    vmovd xmm6, ebp
    vpbroadcastd xmm6, xmm6
    vpcmpgtd xmm6, xmm6, [iota]
    vpmovsxdq ymm6, xmm6
    vmovdqu xmm0, [T + SP_A + rcx * 4]
    vmovdqu xmm1, [T + SP_B + rcx * 4]
    vpsubd xmm2, xmm0, xmm8
    vpsubd xmm3, xmm1, xmm8
    vpsubd xmm4, xmm0, xmm9
    vpsubd xmm5, xmm1, xmm9
    vcvtdq2pd ymm2, xmm2
    vcvtdq2pd ymm3, xmm3
    vcvtdq2pd ymm4, xmm4
    vcvtdq2pd ymm5, xmm5
    vfmsub213pd ymm2, ymm15, ymm14
    vfmadd213pd ymm3, ymm15, ymm14
    vfmsub213pd ymm4, ymm15, ymm14
    vfmadd213pd ymm5, ymm15, ymm14
    vroundpd ymm2, ymm2, 10
    vroundpd ymm3, ymm3, 9
    vroundpd ymm4, ymm4, 10
    vroundpd ymm5, ymm5, 9
%assign reg 2
%rep 4
    vcvtpd2dq xmm%[reg], ymm%[reg]
%if reg & 1
    vpaddd xmm%[reg], xmm%[reg], xmm7
%endif
    vpmaxsd xmm%[reg], xmm%[reg], xmm12
    vpmovzxdq ymm%[reg], xmm%[reg]
    vpsllvq ymm%[reg], ymm13, ymm%[reg]
%assign reg reg + 1
%endrep
    vpsubq ymm3, ymm3, ymm2
    vpsubq ymm5, ymm5, ymm4
    vpand ymm3, ymm3, ymm6
    vpand ymm5, ymm5, ymm6
    vpor ymm10, ymm10, ymm3
    vpor ymm11, ymm11, ymm5
    add ecx, 4
    sub ebp, 4
    ja %%chunk
    vpunpcklqdq ymm0, ymm10, ymm11
    vpunpckhqdq ymm1, ymm10, ymm11
    vpor ymm0, ymm0, ymm1
    vextracti128 xmm1, ymm0, 1
    vpor xmm0, xmm0, xmm1
    vmovq rax, xmm0
    vpextrq rdx, xmm0, 1
%endmacro
