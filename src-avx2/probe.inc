%macro PROBE_FIND 0
    vmovd xmm0, eax
    vpbroadcastd ymm0, xmm0
    vpcmpeqd ymm0, ymm0, [T + PROBE_K]
    vmovmskps ecx, ymm0
    test ecx, ecx
%endmacro
%define PROBE_LANES 8
%define PROBE_NEXT 4
%macro PROBE_JUDGE 0
    vmovsd xmm2, [T + TC.md_rmax]
    vsubsd xmm2, xmm2, [one]
    vextractf128 xmm1, ymm14, 1
    vbroadcastsd ymm2, xmm2
    vbroadcastsd ymm3, [T + TC.md_deduct]
    vbroadcastsd ymm4, [T + TC.md_min]
    vbroadcastss ymm5, [minus_half_s]
    vcvtps2pd ymm0, xmm14
    vcvtps2pd ymm1, xmm1
    vcmppd ymm6, ymm0, ymm2, 1
    vcmppd ymm7, ymm1, ymm2, 1
    vaddpd ymm0, ymm0, ymm0
    vaddpd ymm1, ymm1, ymm1
    vsubpd ymm0, ymm0, ymm3
    vsubpd ymm1, ymm1, ymm3
    vcmppd ymm0, ymm0, ymm4, 13
    vcmppd ymm1, ymm1, ymm4, 13
    vandpd ymm0, ymm0, ymm6
    vandpd ymm1, ymm1, ymm7
    vcmpps ymm5, ymm15, ymm5, 2
    vmovmskpd ecx, ymm0
    vmovmskpd edx, ymm1
    shl edx, 4
    or ecx, edx
    vmovmskps edx, ymm5
    and ecx, edx
%endmacro
%macro PROBE_SPREAD 1
    vmovd xmm2, ecx
    vpbroadcastd ymm2, xmm2
    vpaddd ymm2, ymm2, [%1]
%ifidn %1, probe_steps
    vmovd xmm3, eax
    vpbroadcastd ymm3, xmm3
    vpblendd ymm2, ymm2, ymm3, 16
%endif
    vmovdqa [T + PROBE_K], ymm2
    vextracti128 xmm3, ymm2, 1
    vcvtdq2pd ymm0, xmm2
    vcvtdq2pd ymm1, xmm3
    vbroadcastsd ymm4, [T + TC.sm_step]
    vbroadcastsd ymm5, [T + TC.sm_lo]
    vmulpd ymm0, ymm0, ymm4
    vmulpd ymm1, ymm1, ymm4
    vaddpd ymm0, ymm0, ymm5
    vaddpd ymm1, ymm1, ymm5
%endmacro
%macro PROBE_POINTS 0
    vbroadcastsd ymm6, xmm2
    vbroadcastsd ymm8, xmm3
    vbroadcastsd ymm10, xmm4
    vbroadcastsd ymm11, xmm5
    vmovapd ymm7, ymm6
    vmovapd ymm9, ymm8
    vfmadd231pd ymm6, ymm0, ymm10
    vfmadd231pd ymm7, ymm1, ymm10
    vfmadd231pd ymm8, ymm0, ymm11
    vfmadd231pd ymm9, ymm1, ymm11
    vmovupd [rdi + PROBE_X], ymm6
    vmovupd [rdi + PROBE_X + 32], ymm7
    vmovupd [rdi + PROBE_Y], ymm8
    vmovupd [rdi + PROBE_Y + 32], ymm9
    vcvtpd2dq xmm6, ymm6
    vcvtpd2dq xmm7, ymm7
    vcvtpd2dq xmm8, ymm8
    vcvtpd2dq xmm9, ymm9
    vinserti128 ymm7, ymm6, xmm7, 1
    vinserti128 ymm9, ymm8, xmm9, 1
    vmovdqa ymm8, ymm7
    vcvtsd2ss xmm12, xmm12, xmm12
    vcvtsd2ss xmm4, xmm4, xmm4
    vbroadcastss ymm10, xmm12
    vbroadcastss ymm11, xmm4
    vcvtsd2ss xmm12, xmm12, [T + TC.md_rmax]
    vbroadcastss ymm14, xmm12
    vbroadcastss ymm15, [one_s]
    vpcmpeqd ymm13, ymm13, ymm13
%endmacro
%macro PROBE_SEGMENT 0
    vpbroadcastd ymm0, [T + NEAR_X + rdx * 4]
    vpbroadcastd ymm1, [T + NEAR_Y + rdx * 4]
    vpsubd ymm0, ymm8, ymm0
    vpsubd ymm1, ymm9, ymm1
    vcvtdq2ps ymm0, ymm0
    vcvtdq2ps ymm1, ymm1
    vbroadcastss ymm2, [T + NEAR_FX + rdx * 4]
    vbroadcastss ymm3, [T + NEAR_FY + rdx * 4]
    vmulps ymm4, ymm2, ymm1
    vfnmadd231ps ymm4, ymm3, ymm0
    vmulps ymm5, ymm11, ymm2
    vfnmadd231ps ymm5, ymm10, ymm3
    vbroadcastss ymm12, [one_s]
    vsubps ymm6, ymm12, ymm5
    vdivps ymm6, ymm4, ymm6
    vcmpps ymm4, ymm4, ymm12, 14
    vmovaps ymm7, ymm0
    vfmadd231ps ymm7, ymm6, ymm10
    vmulps ymm7, ymm7, ymm2
    vmovaps ymm12, ymm1
    vfmadd231ps ymm12, ymm6, ymm11
    vfmadd231ps ymm7, ymm12, ymm3
    vbroadcastss ymm12, [half_s]
    vcmpps ymm12, ymm5, ymm12, 1
    vandps ymm4, ymm4, ymm12
    vxorps xmm12, xmm12, xmm12
    vcmpps ymm12, ymm7, ymm12, 13
    vandps ymm4, ymm4, ymm12
    vbroadcastss ymm12, [T + NEAR_FL + rdx * 4]
    vcmpps ymm12, ymm7, ymm12, 2
    vandps ymm4, ymm4, ymm12
    vmulps ymm2, ymm0, ymm10
    vfmadd231ps ymm2, ymm1, ymm11
    vxorps xmm12, xmm12, xmm12
    vsubps ymm2, ymm12, ymm2
    vmulps ymm3, ymm0, ymm0
    vfmadd231ps ymm3, ymm1, ymm1
    vaddps ymm0, ymm2, ymm2
    vmulps ymm1, ymm0, ymm0
    vcmpps ymm1, ymm1, ymm3, 14
    vbroadcastss ymm12, [one_s]
    vcmpps ymm12, ymm2, ymm12, 14
    vandps ymm1, ymm1, ymm12
    vdivps ymm3, ymm3, ymm0
    vbroadcastss ymm12, [plus_inf]
    vblendvps ymm6, ymm12, ymm6, ymm4
    vcmpps ymm12, ymm3, ymm6, 1
    vandps ymm1, ymm1, ymm12
    vblendvps ymm6, ymm6, ymm3, ymm1
    vcmpps ymm4, ymm6, ymm14, 1
    vdivps ymm2, ymm2, ymm6
    vbroadcastss ymm12, [one_s]
    vsubps ymm2, ymm12, ymm2
    vblendvps ymm5, ymm5, ymm2, ymm1
    vblendvps ymm14, ymm14, ymm6, ymm4
    vblendvps ymm15, ymm15, ymm5, ymm4
    vbroadcastss ymm12, [T + NEAR_ID + rdx * 4]
    vorps ymm12, ymm12, ymm1
    vblendvps ymm13, ymm13, ymm12, ymm4
%endmacro
%macro PROBE_STORE 0
    vmovups [rdi], ymm14
    vmovups [rdi + PROBE_COS], ymm15
    vmovups [rdi + PROBE_HIT], ymm13
%endmacro
