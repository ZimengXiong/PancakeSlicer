%macro WALL_CONSTANTS 0
    vbroadcastsd ymm8, [cell_inv]
    vbroadcastsd ymm9, [half]
    lea eax, [r14 * 8]
    vmovd xmm10, eax
    vpbroadcastd ymm10, xmm10
    imul eax, [raster_y]
    add eax, [raster_x]
    vmovd xmm11, eax
    vpbroadcastd ymm11, xmm11
%endmacro
%macro LOOK_UP 2
    vpmulld ymm%2, ymm%2, ymm10
    vpaddd ymm%1, ymm%1, ymm%2
    vpsubd ymm%1, ymm%1, ymm11
%endmacro
%macro LOOK_DOWN 1
    vpsrld ymm4, ymm%1, 5
    vpcmpeqd ymm6, ymm6, ymm6
    vpgatherdd ymm5, [rdi + ymm4 * 4], ymm6
    vpbroadcastd ymm6, [int_31]
    vpandn ymm6, ymm%1, ymm6
    vpsllvd ymm5, ymm5, ymm6
    vmovmskps eax, ymm5
    vpsrad ymm5, ymm5, 31
    vpandn ymm%1, ymm5, ymm%1
%endmacro
%macro STEP_PAIR 1
    vaddpd ymm%1, ymm0, ymm12
    vaddpd ymm6, ymm2, ymm13
    vaddpd ymm0, ymm0, ymm1
    vaddpd ymm2, ymm2, ymm3
    vaddpd ymm4, ymm0, ymm12
    vaddpd ymm5, ymm2, ymm13
    vcvttpd2dq xmm%1, ymm%1
    vcvttpd2dq xmm6, ymm6
    vcvttpd2dq xmm4, ymm4
    vcvttpd2dq xmm5, ymm5
    vinserti128 ymm%1, ymm%1, xmm4, 1
    vinserti128 ymm6, ymm6, xmm5, 1
    LOOK_UP %1, 6
    LOOK_DOWN %1
    and eax, edx
    or r13d, eax
    xor eax, edx
    or r11d, eax
%endmacro
%macro PUT_SAMPLES 3
    vmovdqu ymm4, [%2]
    vpermd ymm5, ymm4, ymm15
    vpcmpgtd ymm5, ymm5, [%3]
    vmovmskps edx, ymm5
    lea rax, [pack8]
    vpmovzxbd ymm6, [rax + rdx * 8]
    vpermd ymm%1, ymm6, ymm%1
    lea eax, [rsi + 1]
    vmovd xmm5, eax
    vpbroadcastd ymm5, xmm5
    vpaddd ymm4, ymm4, ymm5
    vpermd ymm4, ymm6, ymm4
    vmovdqu [T + RAW_SRC + r10 * 4], ymm%1
    vmovdqu [T + RAW_X + r10 * 4], ymm4
    popcnt edx, edx
    add r10d, edx
%endmacro
%macro SHORT_EDGES 0
    mov ecx, ebp
    sub ecx, esi
    jle .sampled
    mov eax, 4
    cmp ecx, eax
    cmova ecx, eax
    vcvtdq2pd ymm0, [r8 + rsi * 4]
    vcvtdq2pd ymm1, [r8 + rsi * 4 + 4]
    vcvtdq2pd ymm2, [r9 + rsi * 4]
    vcvtdq2pd ymm3, [r9 + rsi * 4 + 4]
    vmulpd ymm0, ymm0, ymm8
    vmulpd ymm1, ymm1, ymm8
    vmulpd ymm2, ymm2, ymm8
    vmulpd ymm3, ymm3, ymm8
    vsubpd ymm1, ymm1, ymm0
    vsubpd ymm3, ymm3, ymm2
    vmulpd ymm4, ymm1, ymm1
    vmulpd ymm5, ymm3, ymm3
    vaddpd ymm4, ymm4, ymm5
    vsqrtpd ymm5, ymm4
    vbroadcastsd ymm6, [one]
    vroundpd ymm5, ymm5, 11
    vaddpd ymm5, ymm5, ymm6
    vbroadcastsd ymm7, [four]
    vcmppd ymm14, ymm4, ymm7, 1
    vbroadcastsd ymm12, [two]
    vblendvpd ymm5, ymm5, ymm12, ymm14
    vcmppd ymm14, ymm4, ymm6, 1
    vblendvpd ymm5, ymm5, ymm6, ymm14
    vcmppd ymm14, ymm5, ymm7, 14
    vmovmskpd edx, ymm14
    bts edx, ecx
    tzcnt ecx, edx
    jz .long
    vdivpd ymm1, ymm1, ymm5
    vdivpd ymm3, ymm3, ymm5
    vcvttpd2dq xmm15, ymm5
    vmovd xmm14, ecx
    vpbroadcastd xmm14, xmm14
    vpcmpgtd xmm14, xmm14, [iota]
    vpand xmm15, xmm15, xmm14
    vinserti128 ymm15, ymm15, xmm15, 1
    vmulpd ymm12, ymm1, ymm9
    vmulpd ymm13, ymm3, ymm9
    vpcmpgtd ymm4, ymm15, [pair_low]
    vmovmskps edx, ymm4
    STEP_PAIR 7
    vpcmpgtd ymm4, ymm15, [pair_high]
    vmovmskps edx, ymm4
    vmovdqu ymm4, [weave]
    vpermd ymm7, ymm4, ymm7
    test edx, edx
    jnz %%longer
    PUT_SAMPLES 7, edge_two, step_two
    add esi, ecx
    jmp .batch
%%longer:
    vaddpd ymm0, ymm0, ymm1
    vaddpd ymm2, ymm2, ymm3
    STEP_PAIR 14
    vmovdqu ymm4, [weave]
    vpermd ymm14, ymm4, ymm14
    vpunpcklqdq ymm0, ymm7, ymm14
    vpunpckhqdq ymm1, ymm7, ymm14
    vperm2i128 ymm7, ymm0, ymm1, 0x20
    vperm2i128 ymm14, ymm0, ymm1, 0x31
    PUT_SAMPLES 7, edge_low, step_four
    PUT_SAMPLES 14, edge_high, step_four
    add esi, ecx
%endmacro
%macro FIXED_STEPS 3
    vmulsd xmm%3, xmm%1, [fixed_scale]
    vbroadcastsd ymm4, xmm%3
    vcvtdq2pd ymm5, [iota]
    vmulpd ymm5, ymm4, ymm5
    vcvtdq2pd ymm0, [iota + 16]
    vmulpd ymm4, ymm4, ymm0
    vcvtpd2dq xmm5, ymm5
    vcvtpd2dq xmm4, ymm4
    vinserti128 ymm5, ymm5, xmm4, 1
    vmovdqu [T + SCRATCH + 576 + (%2 - 10) * 32], ymm5
%endmacro
%define ALONG 8
%macro ALONG_EDGE 0
    vmovd xmm0, eax
    vpbroadcastd ymm0, xmm0
    vpaddd ymm0, ymm0, [T + SCRATCH + 576]
    vmovd xmm2, edx
    vpbroadcastd ymm2, xmm2
    vpaddd ymm2, ymm2, [T + SCRATCH + 608]
    vpbroadcastd ymm6, [int_four]
    vpbroadcastd ymm7, [fixed_mask]
    vpaddd ymm4, ymm0, ymm6
    vpaddd ymm5, ymm2, ymm6
    vpand ymm4, ymm4, ymm7
    vpand ymm5, ymm5, ymm7
    vpminud ymm4, ymm4, ymm5
    vpbroadcastd ymm6, [int_seven]
    vpminud ymm6, ymm6, ymm4
    vpcmpeqd ymm4, ymm4, ymm6
    vmovmskps edx, ymm4
    mov eax, ALONG
    cmp ecx, eax
    cmovb eax, ecx
    bzhi edx, edx, eax
    jnz .walk
    vpsrld ymm0, ymm0, FIXED_BITS
    vpsrld ymm2, ymm2, FIXED_BITS
    LOOK_UP 0, 2
    LOOK_DOWN 0
    mov edx, 255
    cmp ecx, ALONG
    jae %%full
    bzhi edx, edx, ecx
%%full:
    and eax, edx
    or r13d, eax
    xor eax, edx
    or r11d, eax
    vmovd xmm1, esi
    vpbroadcastd ymm1, xmm1
    vmovdqu [T + RAW_SRC + r10 * 4], ymm0
    vmovdqu [T + RAW_X + r10 * 4], ymm1
%endmacro
%macro PAIR_BITS 0
    vmovdqu ymm0, [T + RAW_SRC + rcx * 4]
    vmovdqu ymm1, [T + RAW_SRC + rcx * 4 - 4]
    vpxor xmm2, xmm2, xmm2
    vpcmpeqd ymm3, ymm0, ymm2
    vpcmpeqd ymm2, ymm1, ymm2
    vpcmpeqd ymm0, ymm0, ymm1
    vpor ymm2, ymm2, ymm3
    vpor ymm0, ymm0, ymm2
    vmovmskps eax, ymm0
    xor eax, 255
%endmacro
