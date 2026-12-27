    vmovupd ymm0, [rdi + rcx * 8 - 8]
    vmovupd ymm1, [rbp + rcx * 8 - 8]
    vmovupd ymm2, [rdi + rcx * 8]
    vmovupd ymm3, [rbp + rcx * 8]
    vmulpd ymm4, ymm0, ymm2
    vfmadd231pd ymm4, ymm1, ymm3
    vmulpd ymm5, ymm0, ymm3
    vfnmadd231pd ymm5, ymm1, ymm2
    vbroadcastsd ymm6, [one]
    vaddpd ymm6, ymm4, ymm6
    vbroadcastsd ymm15, [T + TC.offset]
    vxorpd xmm14, xmm14, xmm14
    vcmppd ymm10, ymm15, ymm14, 4
    vdivpd ymm7, ymm15, ymm6
    vandpd ymm7, ymm7, ymm10
    vaddpd ymm8, ymm1, ymm3
    vaddpd ymm9, ymm0, ymm2
    vcvtdq2pd ymm12, [r8 + rcx * 4]
    vcvtdq2pd ymm13, [r9 + rcx * 4]
    vfnmadd231pd ymm12, ymm7, ymm8
    vfmadd231pd ymm13, ymm7, ymm9
    vmulpd ymm5, ymm7, ymm5
    vcmppd ymm0, ymm5, ymm14, 14
    vbroadcastsd ymm1, [abs_mask]
    vandpd ymm5, ymm5, ymm1
    vmovupd ymm2, [r14 + rcx * 8 - 8]
    vminpd ymm2, ymm2, [r14 + rcx * 8]
    vcmppd ymm2, ymm5, ymm2, 2
    vbroadcastsd ymm3, [spike_cos]
    vcmppd ymm3, ymm4, ymm3, 13
    vandpd ymm2, ymm2, ymm3
    vbroadcastsd ymm3, [bevel_cos]
    vcmppd ymm3, ymm4, ymm3, 13
    vblendvpd ymm2, ymm3, ymm2, ymm0
    vcmppd ymm3, ymm15, ymm14, 0
    vorpd ymm2, ymm2, ymm3
    mov eax, r13d
    sub eax, ecx
    mov edx, 4
    cmp eax, edx
    cmova eax, edx
    mov edx, 15
    bzhi edx, edx, eax
    vmovmskpd eax, ymm2
    and eax, edx
    cmp eax, edx
    jne .mixed
    vcvtpd2dq xmm12, ymm12
    vcvtpd2dq xmm13, ymm13
    mov eax, esi
    add eax, [T + TC.seed]
    vmovd xmm0, eax
    vpbroadcastd xmm0, xmm0
    vpaddd xmm0, xmm0, [iota]
    vpbroadcastd xmm1, [jitter_mul]
    vpmulld xmm0, xmm0, xmm1
    vpbroadcastd xmm1, [T + TC.jitter]
    vpbroadcastd xmm2, [T + TC.jitter + 4]
    vpbroadcastd xmm3, [T + TC.jitter + 8]
    vpbroadcastd xmm4, [T + TC.jitter + 12]
    vpsrlvd xmm1, xmm0, xmm1
    vpsrlvd xmm2, xmm0, xmm2
    vpand xmm2, xmm2, xmm3
    vpsubd xmm1, xmm1, xmm4
    vpsubd xmm2, xmm2, xmm4
    vpaddd xmm12, xmm12, xmm1
    vpaddd xmm13, xmm13, xmm2
    vmovdqu [T + RAW_X + rsi * 4], xmm12
    vmovdqu [T + RAW_Y + rsi * 4], xmm13
    vmovd xmm0, ecx
    vpbroadcastd xmm0, xmm0
    vpaddd xmm0, xmm0, [iota]
    vmovdqu [T + RAW_SRC + rsi * 4], xmm0
    popcnt edx, edx
    add esi, edx
    add ecx, 4
    cmp ecx, r13d
    jb .corner
    jmp .finish
.mixed:
    vmovupd [T + SCRATCH], ymm12
    vmovupd [T + SCRATCH + 64], ymm13
