%macro ROTATE_VERTEX 1
    vpermilps xmm7, %1, 0xE1
    vxorps xmm7, xmm7, [rotate_flip]
    vmulps xmm7, xmm7, xmm14
    vfmadd231ps xmm7, %1, xmm15
    vblendps %1, %1, xmm7, 3
%endmacro

phase_bbox:
    vbroadcastss xmm0, [plus_inf]
    vbroadcastss xmm1, [minus_inf]
    vxorps xmm2, xmm2, xmm2
    vxorpd xmm3, xmm3, xmm3
    mov rax, [tris]
    vmovups xmm12, [rax]
    vxorps xmm13, xmm13, xmm13
    cmp dword [rot_s], 0
    je .claim
    vbroadcastss xmm14, [rot_s]
    vbroadcastss xmm15, [rot_c]
    ROTATE_VERTEX xmm12
.claim:
    mov eax, TRI_CHUNK
    lock xadd [next_tri], eax
    mov ecx, [ntri]
    sub ecx, eax
    jbe .done
    mov edx, TRI_CHUNK
    cmp ecx, edx
    cmova ecx, edx
    imul rsi, rax, 50
    add rsi, [tris]
.triangle:
    vmovups xmm4, [rsi]
    vmovups xmm5, [rsi + 12]
    vpermilps xmm6, [rsi + 20], 0xF9
    cmp dword [rot_s], 0
    je .bounds
    ROTATE_VERTEX xmm4
    ROTATE_VERTEX xmm5
    ROTATE_VERTEX xmm6
.bounds:
    vminps xmm0, xmm4, xmm0
    vmaxps xmm1, xmm4, xmm1
    vminps xmm0, xmm5, xmm0
    vmaxps xmm1, xmm5, xmm1
    vminps xmm0, xmm6, xmm0
    vmaxps xmm1, xmm6, xmm1
    vfmadd231ps xmm2, xmm4, xmm13
    vfmadd231ps xmm2, xmm5, xmm13
    vfmadd231ps xmm2, xmm6, xmm13
    vsubps xmm4, xmm4, xmm12
    vsubps xmm5, xmm5, xmm12
    vsubps xmm6, xmm6, xmm12
    vpermilps xmm7, xmm5, 0xC9
    vpermilps xmm8, xmm6, 0xD2
    vpermilps xmm9, xmm5, 0xD2
    vpermilps xmm10, xmm6, 0xC9
    vmulps xmm7, xmm7, xmm8
    vfnmadd231ps xmm7, xmm9, xmm10
    vmulps xmm7, xmm7, xmm4
    vcvtps2pd ymm7, xmm7
    vaddpd ymm3, ymm3, ymm7
    add rsi, 50
    dec ecx
    jnz .triangle
    jmp .claim
.done:
    vmovups [T + TC.bbox_lo], xmm0
    vmovups [T + TC.bbox_hi], xmm1
    vcmpunordps xmm2, xmm2, xmm2
    vmovmskps eax, xmm2
