%macro EDGE_BOX 2
    vmovdqu ymm0, [r8 + %1 * 4]
    vmovdqu ymm1, [r8 + %1 * 4 + 4]
    vmovdqu ymm2, [r9 + %1 * 4]
    vmovdqu ymm3, [r9 + %1 * 4 + 4]
    vpminsd ymm4, ymm0, ymm1
    vpmaxsd ymm5, ymm0, ymm1
    vpminsd ymm6, ymm2, ymm3
    vpmaxsd ymm7, ymm2, ymm3
    vpcmpgtd ymm4, ymm4, ymm10
    vpcmpgtd ymm5, ymm8, ymm5
    vpcmpgtd ymm6, ymm6, ymm11
    vpcmpgtd ymm7, ymm9, ymm7
    vpor ymm4, ymm4, ymm5
    vpor ymm6, ymm6, ymm7
    vpor ymm4, ymm4, ymm6
    vmovmskps %2, ymm4
    xor %2, 255
%endmacro

%macro TEST_BOX 2
    EDGE_BOX %1, %2
    add %1, 8
    EDGE_BOX %1, ecx
    sub %1, 8
    shl ecx, 8
    or %2, ecx
%endmacro

find_crossings:
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    lea rbx, [T + RAW_BLOCKS]
    mov r10d, [T + TC.nblocks]
    mov dword [T + TC.nev], 1
    xor ebp, ebp
.outer:
    cmp dword [rbx + rbp * 4 + B_MASK], 0
    je .outer_next
    mov esi, ebp
    shl esi, 4
    mov r11d, ebp
    and r11d, -8
    mov ecx, ebp
    and ecx, 7
    mov edx, 255
    shl edx, cl
.others:
    vpbroadcastd ymm12, [rbx + rbp * 4 + B_X0]
    vpbroadcastd ymm13, [rbx + rbp * 4 + B_Y0]
    vpbroadcastd ymm14, [rbx + rbp * 4 + B_X1]
    vpbroadcastd ymm15, [rbx + rbp * 4 + B_Y1]
    OVERLAP r12d, rbx + r11 * 4, ymm12, ymm13, ymm14, ymm15, edx
    jz .others_next
.pair:
    tzcnt edi, r12d
    blsr r12d, r12d
    add edi, r11d
    vpbroadcastd ymm8, [rbx + rdi * 4 + B_X0]
    vpbroadcastd ymm9, [rbx + rdi * 4 + B_Y0]
    vpbroadcastd ymm10, [rbx + rdi * 4 + B_X1]
    vpbroadcastd ymm11, [rbx + rdi * 4 + B_Y1]
    TEST_BOX rsi, r13d
    and r13d, [rbx + rbp * 4 + B_MASK]
    jz .pair_next
    mov r14d, edi
    shl r14d, 4
.edge:
    tzcnt ecx, r13d
    blsr r13d, r13d
    lea eax, [rsi + rcx]
    vpbroadcastd ymm0, [r8 + rax * 4]
    vpbroadcastd ymm1, [r8 + rax * 4 + 4]
    vpbroadcastd ymm2, [r9 + rax * 4]
    vpbroadcastd ymm3, [r9 + rax * 4 + 4]
    vpminsd ymm8, ymm0, ymm1
    vpmaxsd ymm10, ymm0, ymm1
    vpminsd ymm9, ymm2, ymm3
    vpmaxsd ymm11, ymm2, ymm3
    TEST_BOX r14, edx
    and edx, [rbx + rdi * 4 + B_MASK]
    lea ecx, [rax + 1]
    sub ecx, r14d
    js .tested
    push rdi
    mov edi, -2
    shl edi, cl
    and edx, edi
    pop rdi
.tested:
    test edx, edx
    jz .next
    call test_edges
.next:
    test r13d, r13d
    jnz .edge
.pair_next:
    test r12d, r12d
    jnz .pair
.others_next:
    add r11d, 8
    mov edx, 255
    cmp r11d, r10d
    jb .others
.outer_next:
    inc ebp
    cmp ebp, r10d
    jb .outer
    ret

%macro CROSS 3
    vshufpd %1, %3, %3, 1
    vmulpd %1, %1, %2
    vhsubpd %1, %1, %1
%endmacro

test_edges:
    push rbx
    push rsi
    push rdi
    push r10
    push r11
    push r12
    push r13
    mov r12d, eax
    mov r11d, edx
    LOADPT xmm0, r8, r9, rax
    inc eax
    LOADPT xmm1, r8, r9, rax
    vsubpd xmm2, xmm1, xmm0
    vxorpd xmm15, xmm15, xmm15
.hit:
    tzcnt r13d, r11d
    blsr r11d, r11d
    add r13d, r14d
    lea eax, [r13 + 1]
    LOADPT xmm3, r8, r9, r13
    LOADPT xmm4, r8, r9, rax
    vsubpd xmm5, xmm4, xmm3
    vsubpd xmm6, xmm3, xmm0
    vsubpd xmm7, xmm4, xmm0
    vsubpd xmm8, xmm1, xmm3
    CROSS xmm9, xmm2, xmm6
    CROSS xmm10, xmm2, xmm7
    CROSS xmm11, xmm6, xmm5
    CROSS xmm12, xmm5, xmm8
    vcmppd xmm3, xmm9, xmm15, 14
    vcmppd xmm4, xmm10, xmm15, 14
    vcmppd xmm5, xmm11, xmm15, 14
    vcmppd xmm6, xmm12, xmm15, 14
    vxorpd xmm3, xmm3, xmm4
    vxorpd xmm5, xmm5, xmm6
    vtestpd xmm3, xmm5
    jz .next
    vcmppd xmm3, xmm7, xmm15, 4
    vtestpd xmm3, xmm3
    jz .next
    vsubsd xmm7, xmm11, xmm12
    vdivsd xmm7, xmm11, xmm7
    vsubsd xmm8, xmm9, xmm10
    vdivsd xmm8, xmm9, xmm8
    vmovddup xmm3, xmm7
    vfmadd213pd xmm3, xmm2, xmm0
    vcvtpd2dq xmm3, xmm3
    mov eax, [T + TC.nev]
    cmp eax, NODES - 2
    jae too_complex
    inc dword [T + TC.nev]
    vmovd [T + NODE_X + rax * 4], xmm3
    vpextrd [T + NODE_Y + rax * 4], xmm3, 1
    mov dword [T + NODE_OUT + rax * 4], 0
    lea edx, [rax * 2]
    vmovd ecx, xmm6
    and ecx, 2
    dec ecx
    mov [T + EV_SIGN + rdx * 4], ecx
    vmovd ecx, xmm4
    and ecx, 2
    dec ecx
    mov [T + EV_SIGN + rdx * 4 + 4], ecx
    mov eax, r12d
    vmovapd xmm14, xmm7
    call add_event
    inc edx
    mov eax, r13d
    vmovapd xmm14, xmm8
    call add_event
    lea r8, [T + RAW_X]
.next:
    test r11d, r11d
    jnz .hit
    pop r13
    pop r12
    pop r11
    pop r10
    pop rdi
    pop rsi
    pop rbx
    ret
