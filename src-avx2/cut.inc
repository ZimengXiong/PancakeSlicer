%define LANES 4
%define CUT_K (SCRATCH + 2048)
%define K_RISE CUT_K
%define K_BASE (CUT_K + 32)
%define K_UNITS (CUT_K + 64)
%define K_SHIFT_X (CUT_K + 96)
%define K_SHIFT_Y (CUT_K + 128)
%define K_PLANE (CUT_K + 160)
%define K_ONE (CUT_K + 192)
%define K_FIRST (CUT_K + 224)
%define K_LEVEL (CUT_K + 256)
%define K_FLIP (CUT_K + 272)
%define K_SIGN (CUT_K + 288)
%define K_COS (CUT_K + 304)
%define K_SIN (CUT_K + 320)
%define K_MIDDLE (CUT_K + 336)
%define K_TURN (CUT_K + 352)
%define K_BIAS (CUT_K + 384)
%macro KEEP_D 2
    vbroadcastsd ymm0, %2
    vmovupd [T + %1], ymm0
%endmacro
%macro KEEP_S 2
    vbroadcastss xmm0, %2
    vmovups [T + %1], xmm0
%endmacro
%macro CUT_CONSTANTS 0
    KEEP_D K_RISE, [levels_per]
    KEEP_D K_BASE, [level_shift]
    KEEP_D K_UNITS, [units_per]
    KEEP_D K_SHIFT_X, [shift_xy]
    KEEP_D K_SHIFT_Y, [shift_xy + 8]
    vbroadcastsd ymm15, xmm15
    vmovupd [T + K_BIAS], ymm15
    KEEP_D K_ONE, [one]
    KEEP_D K_FIRST, [first_plane]
    KEEP_S K_SIGN, [int_min]
    KEEP_S K_COS, [rot_c]
    KEEP_S K_SIN, [rot_s]
    vmovd xmm0, eax
    vpbroadcastd xmm0, xmm0
    vmovdqu [T + K_LEVEL], xmm0
    vcvtsi2sd xmm0, xmm0, eax
    test eax, eax
    jnz %%plane
    vmovsd xmm0, [first_plane]
%%plane:
    vbroadcastsd ymm0, xmm0
    vmovupd [T + K_PLANE], ymm0
    xor eax, eax
    sub eax, [flip]
    vmovd xmm0, eax
    vpbroadcastd xmm0, xmm0
    vmovdqu [T + K_FLIP], xmm0
%endmacro
%macro SPIN_VERTEX 2
    vxorps xmm9, %2, [T + K_SIGN]
    vmulps xmm9, xmm9, [T + K_SIN]
    vmulps xmm10, %1, [T + K_SIN]
    vmovups xmm11, [T + K_COS]
    vfmadd231ps xmm9, %1, xmm11
    vfmadd231ps xmm10, %2, xmm11
    vmovaps %1, xmm9
    vmovaps %2, xmm10
%endmacro
%macro VERTEX_LEVEL 2
    vcvtps2pd y%1, x%1
    vfmadd213pd y%1, ymm13, [T + K_BASE]
    vroundpd ymm14, y%1, 10
    vmovupd ymm15, [T + K_FIRST]
    vcmppd ymm15, y%1, ymm15, GT
    vmaxpd ymm14, ymm14, [T + K_ONE]
    vandpd ymm14, ymm14, ymm15
    vcvttpd2dq x%2, ymm14
%endmacro
%macro ORDER 10
    %1 %5, %2, %3, %7
    %1 %5, %5, %4, %8
    %1 %6, %4, %3, %9
    %1 %6, %6, %2, %10
    vxorps %2, %2, %3
    vxorps %2, %2, %4
    vxorps %2, %2, %5
    vxorps %2, %2, %6
%endmacro
%macro CUT_BATCH 0
    ROWS r9, r10, r11, r12
    vmovups ymm0, [r9]
    vmovups ymm1, [r10]
    vmovups ymm2, [r11]
    vmovups ymm3, [r12]
    vunpcklps ymm4, ymm0, ymm1
    vunpckhps ymm5, ymm0, ymm1
    vunpcklps ymm6, ymm2, ymm3
    vunpckhps ymm7, ymm2, ymm3
    vunpcklpd ymm0, ymm4, ymm6
    vunpckhpd ymm1, ymm4, ymm6
    vunpcklpd ymm2, ymm5, ymm7
    vunpckhpd ymm3, ymm5, ymm7
    vextractf128 xmm4, ymm0, 1
    vextractf128 xmm5, ymm1, 1
    vextractf128 xmm6, ymm2, 1
    vextractf128 xmm7, ymm3, 1
    vmovss xmm8, [r9 + 32]
    vinsertps xmm8, xmm8, [r10 + 32], 0x10
    vinsertps xmm8, xmm8, [r11 + 32], 0x20
    vinsertps xmm8, xmm8, [r12 + 32], 0x30
    cmp dword [rot_s], 0
    je %%straight
    SPIN_VERTEX xmm0, xmm1
    SPIN_VERTEX xmm3, xmm4
    SPIN_VERTEX xmm6, xmm7
%%straight:
    vcmpps xmm12, xmm2, xmm5, GT
    vcmpps xmm13, xmm5, xmm8, GT
    vcmpps xmm14, xmm2, xmm8, GT
    vxorps xmm15, xmm12, xmm13
    vxorps xmm15, xmm15, xmm14
    vxorps xmm15, xmm15, [T + K_FLIP]
    vmovdqu [T + K_TURN], xmm15
    vandps xmm15, xmm12, xmm14
    vandps xmm14, xmm13, xmm14
    ORDER vblendvps, xmm0, xmm3, xmm6, xmm9, xmm10, xmm12, xmm14, xmm13, xmm15
    ORDER vblendvps, xmm1, xmm4, xmm7, xmm3, xmm6, xmm12, xmm14, xmm13, xmm15
    ORDER vblendvps, xmm2, xmm5, xmm8, xmm11, xmm4, xmm12, xmm14, xmm13, xmm15
    vmovupd ymm13, [T + K_RISE]
    vmovupd ymm14, [T + K_BASE]
    vcvtps2pd ymm11, xmm11
    vcvtps2pd ymm2, xmm2
    vcvtps2pd ymm12, xmm4
    vfmadd213pd ymm11, ymm13, ymm14
    vfmadd213pd ymm2, ymm13, ymm14
    vfmadd213pd ymm12, ymm13, ymm14
    vcvtps2pd ymm4, xmm9
    vcvtps2pd ymm5, xmm3
    vcvtps2pd ymm7, xmm10
    vcvtps2pd ymm8, xmm6
    vcvtps2pd ymm0, xmm0
    vcvtps2pd ymm1, xmm1
    vmovupd ymm15, [T + K_UNITS]
    vmovupd ymm13, [T + K_SHIFT_X]
    vmovupd ymm14, [T + K_SHIFT_Y]
    vfmadd213pd ymm4, ymm15, ymm13
    vfmadd213pd ymm5, ymm15, ymm14
    vfmadd213pd ymm7, ymm15, ymm13
    vfmadd213pd ymm8, ymm15, ymm14
    vfmadd213pd ymm0, ymm15, ymm13
    vfmadd213pd ymm1, ymm15, ymm14
    vmovupd ymm13, [T + K_PLANE]
    vaddpd ymm3, ymm2, [T + K_BIAS]
    vcmppd ymm3, ymm3, ymm13, GE
    vblendvpd ymm6, ymm0, ymm4, ymm3
    vblendvpd ymm9, ymm1, ymm5, ymm3
    vblendvpd ymm10, ymm2, ymm11, ymm3
    vblendvpd ymm0, ymm7, ymm0, ymm3
    vblendvpd ymm1, ymm8, ymm1, ymm3
    vblendvpd ymm2, ymm12, ymm2, ymm3
    vsubpd ymm7, ymm7, ymm4
    vsubpd ymm8, ymm8, ymm5
    vsubpd ymm12, ymm12, ymm11
    vsubpd ymm0, ymm0, ymm6
    vsubpd ymm1, ymm1, ymm9
    vsubpd ymm2, ymm2, ymm10
    vsubpd ymm11, ymm13, ymm11
    vsubpd ymm10, ymm13, ymm10
    vdivpd ymm7, ymm7, ymm12
    vdivpd ymm8, ymm8, ymm12
    vdivpd ymm0, ymm0, ymm2
    vdivpd ymm1, ymm1, ymm2
    vfmadd213pd ymm7, ymm11, ymm4
    vfmadd213pd ymm8, ymm11, ymm5
    vfmadd213pd ymm0, ymm10, ymm6
    vfmadd213pd ymm1, ymm10, ymm9
    vcvtpd2dq xmm7, ymm7
    vcvtpd2dq xmm8, ymm8
    vcvtpd2dq xmm0, ymm0
    vcvtpd2dq xmm1, ymm1
    vmovdqu xmm2, [T + K_TURN]
    vblendvps xmm3, xmm7, xmm0, xmm2
    vblendvps xmm4, xmm8, xmm1, xmm2
    vblendvps xmm5, xmm0, xmm7, xmm2
    vblendvps xmm6, xmm1, xmm8, xmm2
    vpunpckldq xmm7, xmm3, xmm4
    vpunpckhdq xmm8, xmm3, xmm4
    vpunpckldq xmm9, xmm5, xmm6
    vpunpckhdq xmm10, xmm5, xmm6
    vpunpcklqdq xmm0, xmm7, xmm9
    vpunpckhqdq xmm1, xmm7, xmm9
    vpunpcklqdq xmm2, xmm8, xmm10
    vpunpckhqdq xmm3, xmm8, xmm10
    vmovdqu [rdi], xmm0
    vmovdqu [rdi + 16], xmm1
    vmovdqu [rdi + 32], xmm2
    vmovdqu [rdi + 48], xmm3
%endmacro
