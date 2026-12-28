%macro LANES_APART 1
    vmovdqu ymm0, [r8 + %1]
    vmovdqu ymm1, [r8 + %1 + 4]
    vmovdqu ymm2, [r9 + %1]
    vmovdqu ymm3, [r9 + %1 + 4]
    vpminsd ymm4, ymm0, ymm1
    vpmaxsd ymm5, ymm0, ymm1
    vpminsd ymm6, ymm2, ymm3
    vpmaxsd ymm7, ymm2, ymm3
    vpcmpgtd ymm4, ymm4, ymm14
    vpcmpgtd ymm5, ymm12, ymm5
    vpcmpgtd ymm6, ymm6, ymm15
    vpcmpgtd ymm7, ymm13, ymm7
    vpor ymm4, ymm4, ymm5
    vpor ymm6, ymm6, ymm7
    vpor ymm4, ymm4, ymm6
%endmacro

%macro PUT_LANES 4
    LANES_APART %4 * 4
    vmovmskps edi, ymm4
    LANES_APART %4 * 4 + 32
    vmovmskps ecx, ymm4
    shl ecx, 8
    or edi, ecx
    andn edi, edi, r11d
    movzx ecx, dil
    shr edi, 8
    vpmovzxbd ymm0, [r10 + rcx * 8]
    vpmovzxbd ymm1, [r10 + rdi * 8]
    popcnt ecx, ecx
    popcnt edi, edi
    add ecx, %1d
    vpaddd ymm0, ymm0, ymm8
    vpaddd ymm1, ymm1, ymm8
    vpaddd ymm1, ymm1, ymm11
    vmovdqu [T + %2 + %1 * 4], ymm9
    vmovdqu [T + %2 + %1 * 4 + 32], ymm9
    vmovdqu [T + %3 + %1 * 4], ymm0
    vmovdqu [T + %3 + rcx * 4], ymm1
    lea %1d, [rcx + rdi]
%endmacro

%macro LOAD_ENDS 6
    mov eax, [%1]
    mov ecx, [%1 + 4]
    mov edx, [%1 + 8]
    mov edi, [%1 + 12]
    vmovq xmm%2, [r8 + rax * 4]
    vmovhps xmm%2, xmm%2, [r8 + rcx * 4]
    vmovq xmm%3, [r8 + rdx * 4]
    vmovhps xmm%3, xmm%3, [r8 + rdi * 4]
    vmovq xmm%4, [r9 + rax * 4]
    vmovhps xmm%4, xmm%4, [r9 + rcx * 4]
    vmovq xmm%5, [r9 + rdx * 4]
    vmovhps xmm%5, xmm%5, [r9 + rdi * 4]
    vshufps xmm%6, xmm%2, xmm%3, 0x88
    vshufps xmm%3, xmm%2, xmm%3, 0xDD
    vcvtdq2pd ymm%2, xmm%6
    vcvtdq2pd ymm%3, xmm%3
    vshufps xmm%6, xmm%4, xmm%5, 0x88
    vshufps xmm%5, xmm%4, xmm%5, 0xDD
    vcvtdq2pd ymm%4, xmm%6
    vcvtdq2pd ymm%5, xmm%5
%endmacro

%define TURNED (SCRATCH + 256)
%macro TURN_HALF 3
%assign turn_lo %1 * 4 + 4
%assign turn_hi %1 * 4 + 5
%assign turn_near %1 * 4 + 6
%assign turn_far %1 * 4 + 7
    vmovdqu ymm0, [T + TURNED + %1 * 32 + %2 * 4]
    vmovdqu ymm1, [T + TURNED + 256 + %1 * 32 + %2 * 4]
    vpcmpgtd ymm0, ymm0, ymm%[turn_hi]
    vpcmpgtd ymm2, ymm%[turn_lo], [T + TURNED + 128 + %1 * 32 + %2 * 4]
    vpcmpgtd ymm1, ymm1, ymm%[turn_far]
    vpcmpgtd ymm3, ymm%[turn_near], [T + TURNED + 384 + %1 * 32 + %2 * 4]
    vpor ymm0, ymm0, ymm2
    vpor ymm1, ymm1, ymm3
    vpor ymm%3, ymm0, ymm1
%endmacro

%macro TURN_PAIR 2
    TURN_HALF 0, %1, 12
    TURN_HALF 1, %1, 13
    TURN_HALF 0, (%1 + 1), 14
    TURN_HALF 1, (%1 + 1), 15
    vpackssdw ymm12, ymm12, ymm13
    vpackssdw ymm14, ymm14, ymm15
    vpacksswb ymm12, ymm12, ymm14
    vmovdqu ymm0, [weave]
    vpermd ymm12, ymm0, ymm12
    vpmovmskb %2, ymm12
%endmacro

%macro PUT_LOOPS 1
    test rax, rax
    jz %%none
%%each:
    tzcnt rcx, rax
    blsr rax, rax
    movzx edi, byte [r10 + rcx + %1]
    movzx ecx, byte [r10 + rcx + %1 + 128]
    add edi, edx
    add ecx, edx
    mov [T + MEET_I + r14 * 4], edi
    mov [T + MEET_J + r14 * 4], ecx
    inc r14d
    test rax, rax
    jnz %%each
%%none:
%endmacro

find_loops:
    mov r11d, [T + TC.nloops]
    test r11d, r11d
    jz .done
    lea r10, [turn_first]
    xor ebp, ebp
.block:
    mov edx, [T + LOOPS + rbp * 4]
    popcnt esi, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
    shl esi, 4
    lea rax, [turn_valid]
    add rsi, rax
%assign turn_side 0
%rep 2
%assign turn_lo turn_side * 4 + 4
%assign turn_hi turn_side * 4 + 5
%assign turn_near turn_side * 4 + 6
%assign turn_far turn_side * 4 + 7
    vmovdqu ymm0, [r8 + rdx * 4 + turn_side * 32]
    vmovdqu ymm1, [r8 + rdx * 4 + turn_side * 32 + 4]
    vmovdqu ymm2, [r9 + rdx * 4 + turn_side * 32]
    vmovdqu ymm3, [r9 + rdx * 4 + turn_side * 32 + 4]
    vpminsd ymm%[turn_lo], ymm0, ymm1
    vpmaxsd ymm%[turn_hi], ymm0, ymm1
    vpminsd ymm%[turn_near], ymm2, ymm3
    vpmaxsd ymm%[turn_far], ymm2, ymm3
%assign turn_copy 0
%rep 2
    vmovdqu [T + TURNED + turn_side * 32 + turn_copy], ymm%[turn_lo]
    vmovdqu [T + TURNED + 128 + turn_side * 32 + turn_copy], ymm%[turn_hi]
    vmovdqu [T + TURNED + 256 + turn_side * 32 + turn_copy], ymm%[turn_near]
    vmovdqu [T + TURNED + 384 + turn_side * 32 + turn_copy], ymm%[turn_far]
%assign turn_copy turn_copy + 64
%endrep
%assign turn_side turn_side + 1
%endrep
    TURN_PAIR 2, eax
    TURN_PAIR 4, ecx
    shl rcx, 32
    or rax, rcx
    andn rax, rax, [rsi]
    PUT_LOOPS 0
    TURN_PAIR 6, eax
    TURN_HALF 0, 8, 12
    TURN_HALF 1, 1, 13
    vpackssdw ymm12, ymm12, ymm13
    vpacksswb ymm12, ymm12, ymm12
    vmovdqu ymm0, [weave]
    vpermd ymm12, ymm0, ymm12
    vpmovmskb ecx, ymm12
    shl rcx, 32
    or rax, rcx
    andn rax, rax, [rsi + 8]
    PUT_LOOPS 64
    cmp r14d, HOLD
    jae .full
.next:
    inc ebp
    cmp ebp, r11d
    jb .block
.done:
    ret
.full:
    push rbp
    push r11
    call test_meets
    pop r11
    pop rbp
    lea r10, [turn_first]
    jmp .next

list_edges:
    xor esi, esi
    test r12d, r12d
    jz .done
    lea r10, [pack8]
    vpbroadcastd ymm11, [int_eight]
.pair:
    mov eax, [T + PAIR_I + rsi * 4]
    mov edx, [T + PAIR_J + rsi * 4]
    mov r11d, [rbx + rax * 4 + B_MASK]
    vpbroadcastd ymm9, [T + PAIR_J + rsi * 4]
    vpbroadcastd ymm12, [rbx + rdx * 4 + B_X0]
    vpbroadcastd ymm13, [rbx + rdx * 4 + B_Y0]
    vpbroadcastd ymm14, [rbx + rdx * 4 + B_X1]
    vpbroadcastd ymm15, [rbx + rdx * 4 + B_Y1]
    shl eax, 4
    SPLATD mm8, eax
    PUT_LANES r13, EDGE_J, EDGE_I, rax
    cmp r13d, HOLD
    jae .full
.next:
    inc esi
    cmp esi, r12d
    jb .pair
.done:
    xor r12d, r12d
    ret
.full:
    push rsi
    call list_lanes
    pop rsi
    lea r10, [pack8]
    vpbroadcastd ymm11, [int_eight]
    jmp .next

list_lanes:
    xor esi, esi
    test r13d, r13d
    jz .done
.start:
    lea r10, [pack8]
    lea rbp, [beside]
    vpbroadcastd ymm11, [int_eight]
.edge:
    mov eax, [T + EDGE_I + rsi * 4]
    mov edx, [T + EDGE_J + rsi * 4]
    mov r11d, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
    lea ecx, [rax + 1]
    sub ecx, edx
    mov edi, 18
    cmp ecx, edi
    cmova ecx, edi
    and r11d, [rbp + rcx * 4]
    vpbroadcastd ymm0, [r8 + rax * 4]
    vpbroadcastd ymm1, [r8 + rax * 4 + 4]
    vpbroadcastd ymm2, [r9 + rax * 4]
    vpbroadcastd ymm3, [r9 + rax * 4 + 4]
    vpminsd ymm12, ymm0, ymm1
    vpmaxsd ymm14, ymm0, ymm1
    vpminsd ymm13, ymm2, ymm3
    vpmaxsd ymm15, ymm2, ymm3
    vpbroadcastd ymm9, [T + EDGE_I + rsi * 4]
    SPLATD mm8, edx
    PUT_LANES r14, MEET_I, MEET_J, rdx
    cmp r14d, HOLD
    jae .full
.next:
    inc esi
    cmp esi, r13d
    jb .edge
.done:
    xor r13d, r13d
    ret
.full:
    push rsi
    call test_meets
    pop rsi
    inc esi
    cmp esi, r13d
    jb .start
    jmp .done

meet_batches:
    xor esi, esi
    test r11d, r11d
    jz .done
.order:
    vmovdqu ymm0, [T + MEET_I + rsi * 4]
    vmovdqu ymm1, [T + MEET_J + rsi * 4]
    vpminsd ymm2, ymm0, ymm1
    vpmaxsd ymm3, ymm0, ymm1
    vmovdqu [T + MEET_I + rsi * 4], ymm2
    vmovdqu [T + MEET_J + rsi * 4], ymm3
    add esi, 8
    cmp esi, r11d
    jb .order
    xor esi, esi
    mov r10d, [T + TC.nev]
.batch:
    LOAD_ENDS T + MEET_I + rsi * 4, 0, 1, 2, 3, 8
    LOAD_ENDS T + MEET_J + rsi * 4, 4, 5, 6, 7, 8
    vsubpd ymm8, ymm4, ymm0
    vsubpd ymm9, ymm5, ymm0
    vsubpd ymm10, ymm6, ymm2
    vsubpd ymm11, ymm7, ymm2
    vsubpd ymm12, ymm1, ymm0
    vsubpd ymm13, ymm3, ymm2
    vsubpd ymm1, ymm1, ymm4
    vsubpd ymm3, ymm3, ymm6
    vsubpd ymm5, ymm5, ymm4
    vsubpd ymm7, ymm7, ymm6
    vmulpd ymm14, ymm12, ymm10
    vmulpd ymm12, ymm12, ymm11
    vmulpd ymm10, ymm5, ymm10
    vmulpd ymm3, ymm5, ymm3
    vfnmadd231pd ymm14, ymm13, ymm8
    vfnmadd231pd ymm12, ymm13, ymm9
    vfmsub231pd ymm10, ymm7, ymm8
    vfnmadd231pd ymm3, ymm7, ymm1
    vxorpd xmm15, xmm15, xmm15
    vorpd ymm0, ymm14, ymm12
    vorpd ymm1, ymm10, ymm3
    vorpd ymm0, ymm0, ymm1
    vcmppd ymm0, ymm0, ymm15, 0
    vcmppd ymm14, ymm14, ymm15, 14
    vcmppd ymm12, ymm12, ymm15, 14
    vcmppd ymm10, ymm10, ymm15, 14
    vcmppd ymm3, ymm3, ymm15, 14
    vcmppd ymm9, ymm9, ymm15, 0
    vcmppd ymm11, ymm11, ymm15, 0
    vxorpd ymm14, ymm14, ymm12
    vxorpd ymm10, ymm10, ymm3
    vandpd ymm9, ymm9, ymm11
    vandpd ymm14, ymm14, ymm10
    vandnpd ymm0, ymm9, ymm0
    vmovmskpd eax, ymm0
    test eax, ebp
    jz .apart
    mov dword [T + TC.errors], 1
.apart:
    vandnpd ymm14, ymm9, ymm14
    vmovmskpd eax, ymm14
    and eax, ebp
    lea rcx, [pack4]
    popcnt edx, eax
    shl eax, 4
    vmovdqu xmm0, [rcx + rax]
    vmovdqu xmm1, [T + MEET_I + rsi * 4]
    vmovdqu xmm2, [T + MEET_J + rsi * 4]
    vpermilps xmm1, xmm1, xmm0
    vpermilps xmm2, xmm2, xmm0
    vmovdqu [T + MEET_A + r10 * 4], xmm1
    vmovdqu [T + MEET_B + r10 * 4], xmm2
    add r10d, edx
    add esi, 4
    cmp esi, r11d
    jb .batch
    cmp r10d, NODES - 2
    ja too_complex
    mov [T + TC.nev], r10d
.done:
    ret

%macro PLACE_BATCH 0
    LOAD_ENDS T + MEET_A + rsi * 4, 0, 1, 2, 3, 8
    LOAD_ENDS T + MEET_B + rsi * 4, 4, 5, 6, 7, 8
    vsubpd ymm8, ymm4, ymm0
    vsubpd ymm9, ymm5, ymm0
    vsubpd ymm10, ymm6, ymm2
    vsubpd ymm11, ymm7, ymm2
    vsubpd ymm12, ymm1, ymm0
    vsubpd ymm13, ymm3, ymm2
    vmulpd ymm14, ymm12, ymm10
    vmulpd ymm15, ymm12, ymm11
    vfnmadd231pd ymm14, ymm13, ymm8
    vfnmadd231pd ymm15, ymm13, ymm9
    vsubpd ymm5, ymm5, ymm4
    vsubpd ymm7, ymm7, ymm6
    vsubpd ymm8, ymm0, ymm4
    vsubpd ymm9, ymm1, ymm4
    vsubpd ymm10, ymm2, ymm6
    vsubpd ymm11, ymm3, ymm6
    vmulpd ymm10, ymm5, ymm10
    vmulpd ymm11, ymm5, ymm11
    vfnmadd231pd ymm10, ymm7, ymm8
    vfnmadd231pd ymm11, ymm7, ymm9
    vxorpd xmm1, xmm1, xmm1
    vcmppd ymm3, ymm11, ymm1, 14
    vcmppd ymm4, ymm15, ymm1, 14
    vsubpd ymm11, ymm10, ymm11
    vsubpd ymm15, ymm14, ymm15
    vdivpd ymm10, ymm10, ymm11
    vdivpd ymm14, ymm14, ymm15
    vfmadd213pd ymm12, ymm10, ymm0
    vfmadd213pd ymm13, ymm10, ymm2
    vcvtpd2dq xmm12, ymm12
    vcvtpd2dq xmm13, ymm13
    vmovdqu [T + NODE_X + rsi * 4], xmm12
    vmovdqu [T + NODE_Y + rsi * 4], xmm13
    vmovdqu [T + NODE_OUT + rsi * 4], xmm1
    vunpcklpd ymm0, ymm10, ymm14
    vunpckhpd ymm2, ymm10, ymm14
    vperm2f128 ymm5, ymm0, ymm2, 0x20
    vperm2f128 ymm6, ymm0, ymm2, 0x31
    lea eax, [rsi * 2]
    vmovupd [T + EV_T + rax * 8], ymm5
    vmovupd [T + EV_T + rax * 8 + 32], ymm6
    vandpd ymm3, ymm3, [low_two]
    vandpd ymm4, ymm4, [high_two]
    vorpd ymm3, ymm3, ymm4
    vpcmpeqd ymm4, ymm4, ymm4
    vpaddd ymm3, ymm3, ymm4
    vmovdqu [T + EV_SIGN + rax * 4], ymm3
    add esi, 4
%endmacro
