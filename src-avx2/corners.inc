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
    vdivpd ymm7, ymm15, ymm6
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
    vmovapd ymm11, ymm2
    vmovupd ymm0, [rdi + rcx * 8 - 8]
    vmovupd ymm1, [rbp + rcx * 8 - 8]
    vmovupd ymm2, [rdi + rcx * 8]
    vmovupd ymm3, [rbp + rcx * 8]
    vbroadcastsd ymm10, [one]
    vbroadcastsd ymm9, [abs_mask]
    vbroadcastsd ymm8, [tiny]
    vmulpd ymm5, ymm0, ymm3
    vfnmadd231pd ymm5, ymm1, ymm2
    vmulpd ymm7, ymm5, ymm15
    vcmppd ymm7, ymm7, ymm14, 14
    vmaxpd ymm6, ymm6, ymm8
    vandpd ymm5, ymm5, ymm9
    vdivpd ymm5, ymm5, ymm6
    vmovapd ymm6, ymm10
    vfmadd231pd ymm6, ymm5, ymm5
    vsqrtpd ymm6, ymm6
    vaddpd ymm6, ymm6, ymm10
    vdivpd ymm5, ymm5, ymm6
    vandpd ymm9, ymm9, ymm15
    vmulpd ymm5, ymm5, ymm9
    vandnpd ymm5, ymm7, ymm5
    vcvtdq2pd ymm4, [r8 + rcx * 4]
    vcvtdq2pd ymm6, [r9 + rcx * 4]
    vmovapd ymm8, ymm4
    vmovapd ymm9, ymm6
    vfnmadd231pd ymm8, ymm1, ymm15
    vfmadd231pd ymm9, ymm0, ymm15
    vfmadd231pd ymm8, ymm5, ymm0
    vfmadd231pd ymm9, ymm5, ymm1
    vblendvpd ymm8, ymm8, ymm12, ymm11
    vblendvpd ymm9, ymm9, ymm13, ymm11
    vmovapd ymm10, ymm4
    vmovapd ymm0, ymm6
    vfnmadd231pd ymm10, ymm3, ymm15
    vfmadd231pd ymm0, ymm2, ymm15
    vmovapd ymm1, ymm10
    vmovapd ymm12, ymm0
    vfnmadd231pd ymm1, ymm5, ymm2
    vfnmadd231pd ymm12, ymm5, ymm3
    vblendvpd ymm1, ymm1, ymm4, ymm7
    vblendvpd ymm12, ymm12, ymm6, ymm7
    vcvtpd2dq xmm8, ymm8
    vcvtpd2dq xmm9, ymm9
    vcvtpd2dq xmm1, ymm1
    vcvtpd2dq xmm12, ymm12
    vcvtpd2dq xmm10, ymm10
    vcvtpd2dq xmm0, ymm0
    vinserti128 ymm8, ymm8, xmm9, 1
    vinserti128 ymm1, ymm1, xmm12, 1
    vinserti128 ymm10, ymm10, xmm0, 1
    vpunpckldq ymm0, ymm8, ymm1
    vpunpckhdq ymm1, ymm8, ymm1
    vpunpckldq ymm2, ymm10, ymm10
    vpunpckhdq ymm3, ymm10, ymm10
    vpunpcklqdq ymm4, ymm0, ymm2
    vpunpckhqdq ymm5, ymm0, ymm2
    vpunpcklqdq ymm6, ymm1, ymm3
    vpunpckhqdq ymm8, ymm1, ymm3
    vperm2i128 ymm0, ymm4, ymm5, 0x20
    vperm2i128 ymm1, ymm4, ymm5, 0x31
    vperm2i128 ymm2, ymm6, ymm8, 0x20
    vperm2i128 ymm3, ymm6, ymm8, 0x31
    xor eax, edx
    vmovmskpd r12d, ymm7
    and r12d, eax
    pdep edx, edx, [corner_slots]
    pdep eax, eax, [corner_slots + 4]
    pdep r12d, r12d, [corner_slots + 8]
    or edx, eax
    or edx, r12d
    movzx r12d, dl
    lea rax, [pack8]
    vpmovzxbd ymm4, [rax + r12 * 8]
    popcnt r12d, r12d
    shr edx, 8
    vpmovzxbd ymm5, [rax + rdx * 8]
    popcnt edx, edx
    add r12d, esi
    SPLATD mm6, ecx
    vpaddd ymm7, ymm6, [edge_high]
    vpaddd ymm6, ymm6, [edge_low]
    vpermd ymm0, ymm4, ymm0
    vpermd ymm1, ymm4, ymm1
    vpermd ymm6, ymm4, ymm6
    vpermd ymm2, ymm5, ymm2
    vpermd ymm3, ymm5, ymm3
    vpermd ymm7, ymm5, ymm7
    mov eax, esi
    add eax, [T + TC.seed]
    SPLATD mm8, eax
    mov eax, r12d
    add eax, [T + TC.seed]
    SPLATD mm9, eax
    vpaddd ymm8, ymm8, [iota]
    vpaddd ymm9, ymm9, [iota]
    vpbroadcastd ymm10, [jitter_mul]
    vpmulld ymm8, ymm8, ymm10
    vpmulld ymm9, ymm9, ymm10
    vpbroadcastd ymm10, [T + TC.jitter]
    vpbroadcastd ymm11, [T + TC.jitter + 4]
    vpbroadcastd ymm12, [T + TC.jitter + 8]
    vpbroadcastd ymm13, [T + TC.jitter + 12]
    vpsrlvd ymm4, ymm8, ymm10
    vpsrlvd ymm5, ymm9, ymm10
    vpsrlvd ymm8, ymm8, ymm11
    vpsrlvd ymm9, ymm9, ymm11
    vpand ymm8, ymm8, ymm12
    vpand ymm9, ymm9, ymm12
    vpsubd ymm0, ymm0, ymm13
    vpsubd ymm1, ymm1, ymm13
    vpsubd ymm2, ymm2, ymm13
    vpsubd ymm3, ymm3, ymm13
    vpaddd ymm0, ymm0, ymm4
    vpaddd ymm1, ymm1, ymm8
    vpaddd ymm2, ymm2, ymm5
    vpaddd ymm3, ymm3, ymm9
    vmovdqu [T + RAW_X + rsi * 4], ymm0
    vmovdqu [T + RAW_Y + rsi * 4], ymm1
    vmovdqu [T + RAW_SRC + rsi * 4], ymm6
    vmovdqu [T + RAW_X + r12 * 4], ymm2
    vmovdqu [T + RAW_Y + r12 * 4], ymm3
    vmovdqu [T + RAW_SRC + r12 * 4], ymm7
    lea esi, [r12 + rdx]
    add ecx, 4
