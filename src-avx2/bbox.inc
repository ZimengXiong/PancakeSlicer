%macro ROTATE_V4 2
    vxorps xmm10, %2, [T + SCRATCH + 96]
    vmulps xmm10, xmm10, [T + SCRATCH + 112]
    vmulps xmm11, %1, [T + SCRATCH + 112]
    vmovups xmm12, [T + SCRATCH + 128]
    vfmadd231ps xmm10, %1, xmm12
    vfmadd231ps xmm11, %2, xmm12
    vmovaps %1, xmm10
    vmovaps %2, xmm11
%endmacro
%macro HMINPS4 1
    vpermilps xmm0, %1, 0x4E
    vminps %1, %1, xmm0
    vpermilps xmm0, %1, 0xB1
    vminss %1, %1, xmm0
%endmacro
%macro HMAXPS4 1
    vpermilps xmm0, %1, 0x4E
    vmaxps %1, %1, xmm0
    vpermilps xmm0, %1, 0xB1
    vmaxss %1, %1, xmm0
%endmacro

phase_bbox:
    vbroadcastss xmm9, [plus_inf]
    vmovaps xmm10, xmm9
    vmovaps xmm11, xmm9
    vbroadcastss xmm12, [minus_inf]
    vmovaps xmm13, xmm12
    vmovaps [T + SCRATCH + 144], xmm12
    vxorps xmm0, xmm0, xmm0
    vmovaps [T + SCRATCH + 64], xmm0
    vmovaps [T + SCRATCH + 80], xmm0
    vxorpd xmm15, xmm15, xmm15
    vpbroadcastd xmm0, [int_min]
    vmovdqu [T + SCRATCH + 96], xmm0
    vbroadcastss xmm0, [rot_s]
    vmovups [T + SCRATCH + 112], xmm0
    vbroadcastss xmm0, [rot_c]
    vmovups [T + SCRATCH + 128], xmm0
    mov rax, [tris]
    vmovups xmm4, [rax]
    cmp dword [rot_s], 0
    je .ref_ready
    vpermilps xmm5, xmm4, 0xE1
    vxorps xmm5, xmm5, [rotate_flip]
    vmulps xmm5, xmm5, [T + SCRATCH + 112]
    vfmadd231ps xmm5, xmm4, [T + SCRATCH + 128]
    vblendps xmm4, xmm4, xmm5, 3
.ref_ready:
    vbroadcastss xmm0, xmm4
    vmovups [T + SCRATCH], xmm0
    vpermilps xmm5, xmm4, 0x55
    vbroadcastss xmm0, xmm5
    vmovups [T + SCRATCH + 16], xmm0
    vpermilps xmm5, xmm4, 0xAA
    vbroadcastss xmm0, xmm5
    vmovups [T + SCRATCH + 32], xmm0
.claim:
    mov eax, 1
    lock xadd [next_tri], eax
    cmp eax, [nchunks]
    jae .done
    mov rbx, [T + TC.overflow]
    lea r8, [chunk_spans]
    mov [r8 + rax * 8], rbx
    CHUNK_RANGE
    lea eax, [rdx + 7]
    and eax, -8
    lea rax, [rbx + rax * 8]
    mov [T + TC.overflow], rax
    mov ecx, edx
    cmp ecx, 4
    jb .tail
.vec4:
    vmovups ymm0, [rsi]
    vmovups ymm1, [rsi + 50]
    vmovups ymm2, [rsi + 100]
    vmovups ymm3, [rsi + 150]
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
    vmovss xmm8, [rsi + 32]
    vinsertps xmm8, xmm8, [rsi + 82], 0x10
    vinsertps xmm8, xmm8, [rsi + 132], 0x20
    vinsertps xmm8, xmm8, [rsi + 182], 0x30
    cmp dword [rot_s], 0
    je .straight
    vmovaps [T + SCRATCH + 160], xmm10
    vmovaps [T + SCRATCH + 176], xmm11
    vmovaps [T + SCRATCH + 192], xmm12
    ROTATE_V4 xmm0, xmm1
    ROTATE_V4 xmm3, xmm4
    ROTATE_V4 xmm6, xmm7
    vmovaps xmm10, [T + SCRATCH + 160]
    vmovaps xmm11, [T + SCRATCH + 176]
    vmovaps xmm12, [T + SCRATCH + 192]
.straight:
    vminps xmm9, xmm0, xmm9
    vminps xmm9, xmm3, xmm9
    vminps xmm9, xmm6, xmm9
    vmaxps xmm12, xmm0, xmm12
    vmaxps xmm12, xmm3, xmm12
    vmaxps xmm12, xmm6, xmm12
    vminps xmm10, xmm1, xmm10
    vminps xmm10, xmm4, xmm10
    vminps xmm10, xmm7, xmm10
    vmaxps xmm13, xmm1, xmm13
    vmaxps xmm13, xmm4, xmm13
    vmaxps xmm13, xmm7, xmm13
    vminps xmm14, xmm2, xmm5
    vminps xmm14, xmm14, xmm8
    vmovups [rbx], xmm14
    vminps xmm11, xmm11, xmm14
    vmaxps xmm14, xmm2, xmm5
    vmaxps xmm14, xmm14, xmm8
    vmovups [rbx + 16], xmm14
    vmaxps xmm14, xmm14, [T + SCRATCH + 144]
    vmovaps [T + SCRATCH + 144], xmm14
    add rbx, 32
    vmulps xmm14, xmm0, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm1, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm2, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm3, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm4, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm5, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm6, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm7, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm8, [T + SCRATCH + 80]
    vorps xmm14, xmm14, [T + SCRATCH + 64]
    vmovaps [T + SCRATCH + 64], xmm14
    vsubps xmm0, xmm0, [T + SCRATCH]
    vsubps xmm1, xmm1, [T + SCRATCH + 16]
    vsubps xmm2, xmm2, [T + SCRATCH + 32]
    vsubps xmm3, xmm3, [T + SCRATCH]
    vsubps xmm4, xmm4, [T + SCRATCH + 16]
    vsubps xmm5, xmm5, [T + SCRATCH + 32]
    vsubps xmm6, xmm6, [T + SCRATCH]
    vsubps xmm7, xmm7, [T + SCRATCH + 16]
    vsubps xmm8, xmm8, [T + SCRATCH + 32]
    vmulps xmm14, xmm4, xmm8
    vfnmadd231ps xmm14, xmm5, xmm7
    vmulps xmm0, xmm0, xmm14
    vmulps xmm14, xmm5, xmm6
    vfnmadd231ps xmm14, xmm3, xmm8
    vmulps xmm1, xmm1, xmm14
    vmulps xmm14, xmm3, xmm7
    vfnmadd231ps xmm14, xmm4, xmm6
    vmulps xmm2, xmm2, xmm14
    vcvtps2pd ymm0, xmm0
    vcvtps2pd ymm1, xmm1
    vcvtps2pd ymm2, xmm2
    vaddpd ymm15, ymm15, ymm0
    vaddpd ymm15, ymm15, ymm1
    vaddpd ymm15, ymm15, ymm2
    add rsi, 200
    sub ecx, 4
    cmp ecx, 4
    jae .vec4
    test ecx, ecx
    jz .claim
.tail:
    vmovd xmm0, ecx
    vpbroadcastd xmm0, xmm0
    vpcmpgtd xmm0, xmm0, [iota]
    vpmovsxdq ymm0, xmm0
    vmovdqu [T + SCRATCH + 256], ymm0
    lea rdi, [T + SCRATCH + 320]
    xor edx, edx
.pad:
    vmovups ymm0, [rsi]
    vmovups [rdi], ymm0
    mov eax, [rsi + 32]
    mov [rdi + 32], eax
    lea r8, [rsi + 50]
    dec ecx
    cmovg rsi, r8
    add rdi, 50
    inc edx
    cmp edx, 4
    jb .pad
    lea rsi, [T + SCRATCH + 320]
    vmovups ymm0, [rsi]
    vmovups ymm1, [rsi + 50]
    vmovups ymm2, [rsi + 100]
    vmovups ymm3, [rsi + 150]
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
    vmovss xmm8, [rsi + 32]
    vinsertps xmm8, xmm8, [rsi + 82], 0x10
    vinsertps xmm8, xmm8, [rsi + 132], 0x20
    vinsertps xmm8, xmm8, [rsi + 182], 0x30
    cmp dword [rot_s], 0
    je .t_straight
    vmovaps [T + SCRATCH + 160], xmm10
    vmovaps [T + SCRATCH + 176], xmm11
    vmovaps [T + SCRATCH + 192], xmm12
    ROTATE_V4 xmm0, xmm1
    ROTATE_V4 xmm3, xmm4
    ROTATE_V4 xmm6, xmm7
    vmovaps xmm10, [T + SCRATCH + 160]
    vmovaps xmm11, [T + SCRATCH + 176]
    vmovaps xmm12, [T + SCRATCH + 192]
.t_straight:
    vminps xmm9, xmm0, xmm9
    vminps xmm9, xmm3, xmm9
    vminps xmm9, xmm6, xmm9
    vmaxps xmm12, xmm0, xmm12
    vmaxps xmm12, xmm3, xmm12
    vmaxps xmm12, xmm6, xmm12
    vminps xmm10, xmm1, xmm10
    vminps xmm10, xmm4, xmm10
    vminps xmm10, xmm7, xmm10
    vmaxps xmm13, xmm1, xmm13
    vmaxps xmm13, xmm4, xmm13
    vmaxps xmm13, xmm7, xmm13
    vminps xmm14, xmm2, xmm5
    vminps xmm14, xmm14, xmm8
    vmovups [rbx], xmm14
    vminps xmm11, xmm11, xmm14
    vmaxps xmm14, xmm2, xmm5
    vmaxps xmm14, xmm14, xmm8
    vmovups [rbx + 16], xmm14
    vmaxps xmm14, xmm14, [T + SCRATCH + 144]
    vmovaps [T + SCRATCH + 144], xmm14
    add rbx, 32
    vmulps xmm14, xmm0, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm1, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm2, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm3, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm4, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm5, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm6, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm7, [T + SCRATCH + 80]
    vfmadd231ps xmm14, xmm8, [T + SCRATCH + 80]
    vorps xmm14, xmm14, [T + SCRATCH + 64]
    vmovaps [T + SCRATCH + 64], xmm14
    vsubps xmm0, xmm0, [T + SCRATCH]
    vsubps xmm1, xmm1, [T + SCRATCH + 16]
    vsubps xmm2, xmm2, [T + SCRATCH + 32]
    vsubps xmm3, xmm3, [T + SCRATCH]
    vsubps xmm4, xmm4, [T + SCRATCH + 16]
    vsubps xmm5, xmm5, [T + SCRATCH + 32]
    vsubps xmm6, xmm6, [T + SCRATCH]
    vsubps xmm7, xmm7, [T + SCRATCH + 16]
    vsubps xmm8, xmm8, [T + SCRATCH + 32]
    vmulps xmm14, xmm4, xmm8
    vfnmadd231ps xmm14, xmm5, xmm7
    vmulps xmm0, xmm0, xmm14
    vmulps xmm14, xmm5, xmm6
    vfnmadd231ps xmm14, xmm3, xmm8
    vmulps xmm1, xmm1, xmm14
    vmulps xmm14, xmm3, xmm7
    vfnmadd231ps xmm14, xmm4, xmm6
    vmulps xmm2, xmm2, xmm14
    vmovdqu ymm14, [T + SCRATCH + 256]
    vcvtps2pd ymm0, xmm0
    vcvtps2pd ymm1, xmm1
    vcvtps2pd ymm2, xmm2
    vandpd ymm0, ymm0, ymm14
    vandpd ymm1, ymm1, ymm14
    vandpd ymm2, ymm2, ymm14
    vaddpd ymm15, ymm15, ymm0
    vaddpd ymm15, ymm15, ymm1
    vaddpd ymm15, ymm15, ymm2
    jmp .claim
.done:
    HMINPS4 xmm9
    vmovss [T + TC.bbox_lo], xmm9
    HMINPS4 xmm10
    vmovss [T + TC.bbox_lo + 4], xmm10
    HMINPS4 xmm11
    vmovss [T + TC.bbox_lo + 8], xmm11
    mov dword [T + TC.bbox_lo + 12], 0
    HMAXPS4 xmm12
    vmovss [T + TC.bbox_hi], xmm12
    HMAXPS4 xmm13
    vmovss [T + TC.bbox_hi + 4], xmm13
    vmovaps xmm14, [T + SCRATCH + 144]
    HMAXPS4 xmm14
    vmovss [T + TC.bbox_hi + 8], xmm14
    mov dword [T + TC.bbox_hi + 12], 0
    vmovaps xmm2, [T + SCRATCH + 64]
    vcmpunordps xmm2, xmm2, xmm2
    vmovmskps eax, xmm2
    vmovapd ymm3, ymm15
