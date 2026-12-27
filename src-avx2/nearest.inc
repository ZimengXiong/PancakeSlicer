    vbroadcastss ymm0, [plus_inf]
    vblendvps ymm3, ymm0, ymm3, ymm5
    vblendvps ymm4, ymm0, ymm4, ymm6
    vminps ymm5, ymm3, ymm4
    vextractf128 xmm6, ymm5, 1
    vminps xmm5, xmm5, xmm6
    vpermilps xmm6, xmm5, 0x4E
    vminps xmm5, xmm5, xmm6
    vpermilps xmm6, xmm5, 0xB1
    vminss xmm5, xmm5, xmm6
    vbroadcastss ymm5, xmm5
    vcmpps ymm3, ymm3, ymm5, 0
    vcmpps ymm4, ymm4, ymm5, 0
    vmovmskps eax, ymm3
    vmovmskps ecx, ymm4
    shl ecx, 8
    or eax, ecx
