    vbroadcastsd ymm10, [per_hundred]
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    lea r8, [r8 + rsi * 4]
    lea r9, [r9 + rsi * 4]
    lea r10, [T + UMX]
    lea r11, [T + UMY]
    xor ecx, ecx
    test edx, edx
    jnz .reversed
    mov eax, r12d
    dec eax
    mov eax, [r8 + rax * 4]
    mov [T + TC.posx], eax
    mov eax, r12d
    dec eax
    mov eax, [r9 + rax * 4]
    mov [T + TC.posy], eax
.forward:
    vcvtdq2pd ymm0, [r8 + rcx * 4]
    vcvtdq2pd ymm1, [r9 + rcx * 4]
    vmulpd ymm0, ymm0, ymm10
    vmulpd ymm1, ymm1, ymm10
    vcvtpd2dq xmm0, ymm0
    vcvtpd2dq xmm1, ymm1
    vmovdqu [r10 + rcx * 4], xmm0
    vmovdqu [r11 + rcx * 4], xmm1
    add ecx, 4
    cmp ecx, r12d
    jb .forward
    jmp .converted
.reversed:
    mov eax, [r8]
    mov [T + TC.posx], eax
    mov eax, [r9]
    mov [T + TC.posy], eax
    mov eax, r12d
.backward:
    movsxd rbx, eax
    vpshufd xmm0, [r8 + rbx * 4 - 16], 0x1B
    vpshufd xmm1, [r9 + rbx * 4 - 16], 0x1B
    vcvtdq2pd ymm0, xmm0
    vcvtdq2pd ymm1, xmm1
    vmulpd ymm0, ymm0, ymm10
    vmulpd ymm1, ymm1, ymm10
    vcvtpd2dq xmm0, ymm0
    vcvtpd2dq xmm1, ymm1
    vmovdqu [r10 + rcx * 4], xmm0
    vmovdqu [r11 + rcx * 4], xmm1
    sub eax, 4
    add ecx, 4
    cmp ecx, r12d
    jb .backward
.converted:
    vbroadcastsd ymm13, [T + TC.flow]
    vbroadcastsd ymm14, [T + TC.loss]
    cmp r13d, ROLE_FOOT
    jb .bead
    vbroadcastsd ymm9, [half]
    vmulpd ymm13, ymm13, ymm9
    vmulpd ymm14, ymm14, ymm9
.bead:
    lea rbp, [T + UMC]
    mov dword [T + TC.save + 40], 0
    vxorps xmm0, xmm0, xmm0
    vucomiss xmm12, xmm0
    jne .constant
    lea r8, [T + PV_W]
    lea r8, [r8 + rsi * 4]
    mov dword [T + TC.save + 40], 1
    xor ecx, ecx
    mov eax, r12d
    vmovss xmm12, [r8]
.widths:
    test edx, edx
    jnz .widths_back
    vcvtps2pd ymm0, [r8 + rcx * 4]
    jmp .widths_store
.widths_back:
    movsxd rbx, eax
    vpshufd xmm0, [r8 + rbx * 4 - 16], 0x1B
    vcvtps2pd ymm0, xmm0
    sub eax, 4
.widths_store:
    vsubpd ymm0, ymm0, ymm14
    vmulpd ymm0, ymm0, ymm13
    vmovupd [rbp + rcx * 8], ymm0
    add ecx, 4
    cmp ecx, r12d
    jb .widths
    xor ecx, ecx
    vbroadcastsd ymm9, [half]
.average:
    vmovupd ymm0, [rbp + rcx * 8]
    vaddpd ymm0, ymm0, [rbp + rcx * 8 + 8]
    vmulpd ymm0, ymm0, ymm9
    vmovupd [rbp + rcx * 8], ymm0
    add ecx, 4
    cmp ecx, r12d
    jb .average
    jmp .flow
.constant:
    vcvtss2sd xmm0, xmm0, xmm12
    vsubsd xmm0, xmm0, xmm14
    vmulsd xmm0, xmm0, xmm13
    vbroadcastsd ymm0, xmm0
    xor ecx, ecx
.fill_flow:
    vmovupd [rbp + rcx * 8], ymm0
    add ecx, 4
    cmp ecx, r12d
    jb .fill_flow
.flow:
    lea r8, [T + UME]
    lea ebx, [r12 - 1]
