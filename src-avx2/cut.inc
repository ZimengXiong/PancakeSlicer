    vmovups ymm1, [rsi]
    cmp dword [rot_s], 0
    je .unrotated
    vmovdqu ymm8, [rotate_idx]
    vpermps ymm8, ymm8, ymm1
    vxorps ymm8, ymm8, [rotate_flip]
    vbroadcastss ymm9, [rot_s]
    vmulps ymm8, ymm8, ymm9
    vbroadcastss ymm9, [rot_c]
    vfmadd231ps ymm8, ymm1, ymm9
    vblendps ymm1, ymm1, ymm8, 0xDB
.unrotated:
%macro CUT_PAIR 4
    vmovd xmm9, [r10 + %1]
    vpinsrd xmm9, xmm9, [r10 + %1 + 8], 1
    vpmovzxbd ymm9, xmm9
    vpermps ymm9, ymm9, ymm1
    vcvtps2pd %2, xmm9
    vextractf128 xmm9, ymm9, 1
    vcvtps2pd ymm9, xmm9
    vfmadd213pd %2, ymm13, ymm12
    vfmadd213pd ymm9, ymm13, ymm12
    vsubpd %4, ymm9, %2
    vmovd xmm9, [r10 + %1 + 16]
    vpinsrd xmm9, xmm9, [r10 + %1 + 24], 1
    vpmovzxbd ymm9, xmm9
    vpsubd ymm9, ymm9, ymm10
    vpermps ymm9, ymm9, ymm0
    vcvtps2pd %3, xmm9
    vextractf128 xmm9, ymm9, 1
    vcvtps2pd ymm9, xmm9
    vfmadd213pd %3, ymm15, ymm14
    vfmadd213pd ymm9, ymm15, ymm14
    vsubpd ymm9, ymm9, %3
    vdivpd %4, %4, ymm9
%endmacro
    CUT_PAIR 0, ymm2, ymm3, ymm4
    CUT_PAIR 4, ymm5, ymm6, ymm7
