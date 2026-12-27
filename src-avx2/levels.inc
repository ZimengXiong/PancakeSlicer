%macro LEVEL_CONST 0
    vbroadcastsd ymm15, [levels_per]
    vbroadcastsd ymm14, [level_shift]
    vmovdqu ymm11, [pick_z]
%endmacro

%macro TRI_LEVELS 0
    vmovups ymm0, [rsi + 4]
    vpermps ymm1, ymm11, ymm0
    vcvtps2pd ymm1, xmm1
    vfmadd213pd ymm1, ymm15, ymm14
    vroundpd ymm2, ymm1, 10
    vbroadcastsd ymm3, [first_plane]
    vcmppd ymm3, ymm1, ymm3, GT
    vbroadcastsd ymm4, [one]
    vmaxpd ymm2, ymm2, ymm4
    vandpd ymm2, ymm2, ymm3
    vcvttpd2dq xmm2, ymm2
%endmacro
