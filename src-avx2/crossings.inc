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
    call sort_raw_blocks
    test eax, eax
    jz .linear_start
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    mov r10d, eax
    xor ebp, ebp
.sp_outer:
    mov eax, [T + SB_ORIG + rbp * 4]
    mov [T + SCRATCH + 544], eax
    mov edx, [T + SB_BLOCKS + B_X1 + rbp * 4]
    mov [T + SCRATCH + 548], edx
    mov r11d, ebp
    mov edx, [rbx + rax * 4 + B_MASK]
    cmp edx, 3
    jbe .sp_mono
    mov esi, eax
    shl esi, 4
    vpxor ymm7, ymm7, ymm7
    vmovdqu ymm0, [r8 + rsi * 4 + 4]
    vpsubd ymm0, ymm0, [r8 + rsi * 4]
    vmovdqu ymm1, [r8 + rsi * 4 + 36]
    vpsubd ymm1, ymm1, [r8 + rsi * 4 + 32]
    vpcmpgtd ymm2, ymm0, ymm7
    vpcmpgtd ymm3, ymm1, ymm7
    vmovmskps eax, ymm2
    vmovmskps ecx, ymm3
    shl ecx, 8
    or eax, ecx
    and eax, edx
    cmp eax, edx
    je .sp_mono
    vpcmpgtd ymm2, ymm7, ymm0
    vpcmpgtd ymm3, ymm7, ymm1
    vmovmskps eax, ymm2
    vmovmskps ecx, ymm3
    shl ecx, 8
    or eax, ecx
    and eax, edx
    cmp eax, edx
    je .sp_mono
    vmovdqu ymm0, [r9 + rsi * 4 + 4]
    vpsubd ymm0, ymm0, [r9 + rsi * 4]
    vmovdqu ymm1, [r9 + rsi * 4 + 36]
    vpsubd ymm1, ymm1, [r9 + rsi * 4 + 32]
    vpcmpgtd ymm2, ymm0, ymm7
    vpcmpgtd ymm3, ymm1, ymm7
    vmovmskps eax, ymm2
    vmovmskps ecx, ymm3
    shl ecx, 8
    or eax, ecx
    and eax, edx
    cmp eax, edx
    je .sp_mono
    vpcmpgtd ymm2, ymm7, ymm0
    vpcmpgtd ymm3, ymm7, ymm1
    vmovmskps eax, ymm2
    vmovmskps ecx, ymm3
    shl ecx, 8
    or eax, ecx
    and eax, edx
    cmp eax, edx
    je .sp_mono
    SPLATD mm6, edx
    vpand ymm0, ymm6, [lane_bits]
    vpsrld ymm6, ymm6, 8
    vpand ymm1, ymm6, [lane_bits]
    vpcmpeqd ymm14, ymm0, [lane_bits]
    vpcmpeqd ymm15, ymm1, [lane_bits]
    vpbroadcastd ymm13, [int_max]
%assign box_half 0
%rep 2
%assign box_lx box_half * 4 + 4
%assign box_hx box_half * 4 + 5
%assign box_ly box_half * 4 + 6
%assign box_hy box_half * 4 + 7
    vmovdqu ymm0, [r8 + rsi * 4 + box_half * 32]
    vmovdqu ymm1, [r8 + rsi * 4 + box_half * 32 + 4]
    vmovdqu ymm2, [r9 + rsi * 4 + box_half * 32]
    vmovdqu ymm3, [r9 + rsi * 4 + box_half * 32 + 4]
    vpminsd ymm%[box_lx], ymm0, ymm1
    vpmaxsd ymm%[box_hx], ymm0, ymm1
    vpminsd ymm%[box_ly], ymm2, ymm3
    vpmaxsd ymm%[box_hy], ymm2, ymm3
%assign box_half box_half + 1
%endrep
    vpblendvb ymm4, ymm13, ymm4, ymm14
    vpblendvb ymm8, ymm13, ymm8, ymm15
%assign box_half 0
%rep 2
%assign box_lx box_half * 4 + 4
%assign box_hx box_half * 4 + 5
%assign box_ly box_half * 4 + 6
%assign box_hy box_half * 4 + 7
%assign box_copy 0
%rep 2
    vmovdqu [T + SCRATCH + 256 + box_half * 32 + box_copy * 64], ymm%[box_lx]
    vmovdqu [T + SCRATCH + 384 + box_half * 32 + box_copy * 64], ymm%[box_hx]
    vmovdqu [T + SCRATCH + 640 + box_half * 32 + box_copy * 64], ymm%[box_ly]
    vmovdqu [T + SCRATCH + 768 + box_half * 32 + box_copy * 64], ymm%[box_hy]
%assign box_copy box_copy + 1
%endrep
%assign box_half box_half + 1
%endrep
    xor ecx, ecx
%assign box_turn 1
%rep 8
%assign box_half 0
%rep 2
%assign box_lx box_half * 4 + 4
%assign box_hx box_half * 4 + 5
%assign box_ly box_half * 4 + 6
%assign box_hy box_half * 4 + 7
    vmovdqu ymm0, [T + SCRATCH + 256 + box_half * 32 + box_turn * 4]
    vmovdqu ymm2, [T + SCRATCH + 640 + box_half * 32 + box_turn * 4]
    vpcmpgtd ymm0, ymm0, ymm%[box_hx]
    vpcmpgtd ymm1, ymm%[box_lx], [T + SCRATCH + 384 + box_half * 32 + box_turn * 4]
    vpcmpgtd ymm2, ymm2, ymm%[box_hy]
    vpcmpgtd ymm3, ymm%[box_ly], [T + SCRATCH + 768 + box_half * 32 + box_turn * 4]
    vpor ymm0, ymm0, ymm1
    vpor ymm2, ymm2, ymm3
    vpor ymm0, ymm0, ymm2
    vmovmskps eax, ymm0
    xor eax, 255
%if box_turn == 1
%if box_half == 1
    and eax, 128
%else
    xor eax, eax
%endif
%endif
    popcnt eax, eax
    add ecx, eax
%assign box_half box_half + 1
%endrep
%assign box_turn box_turn + 1
%endrep
    CLOSED_PAIRS
    jne .sp_prep_outer
.sp_mono:
    inc r11d
    cmp r11d, r10d
    jae .sp_outer_next
.sp_prep_outer:
    mov eax, [T + SB_BLOCKS + B_X0 + r11 * 4]
    cmp eax, [T + SCRATCH + 548]
    jg .sp_outer_next
    mov esi, [T + SCRATCH + 544]
    shl esi, 4
    vmovdqu ymm0, [r8 + rsi * 4]
    vmovdqu ymm1, [r8 + rsi * 4 + 4]
    vmovdqu ymm2, [r9 + rsi * 4]
    vmovdqu ymm3, [r9 + rsi * 4 + 4]
    vpminsd ymm4, ymm0, ymm1
    vpmaxsd ymm5, ymm0, ymm1
    vpminsd ymm6, ymm2, ymm3
    vpmaxsd ymm7, ymm2, ymm3
    vmovdqa [T + SCRATCH + 576], ymm4
    vmovdqa [T + SCRATCH + 608], ymm5
    vmovdqa [T + SCRATCH + 640], ymm6
    vmovdqa [T + SCRATCH + 672], ymm7
    vmovdqu ymm0, [r8 + rsi * 4 + 32]
    vmovdqu ymm1, [r8 + rsi * 4 + 36]
    vmovdqu ymm2, [r9 + rsi * 4 + 32]
    vmovdqu ymm3, [r9 + rsi * 4 + 36]
    vpminsd ymm4, ymm0, ymm1
    vpmaxsd ymm5, ymm0, ymm1
    vpminsd ymm6, ymm2, ymm3
    vpmaxsd ymm7, ymm2, ymm3
    vmovdqa [T + SCRATCH + 704], ymm4
    vmovdqa [T + SCRATCH + 736], ymm5
    vmovdqa [T + SCRATCH + 768], ymm6
    vmovdqa [T + SCRATCH + 800], ymm7
.sp_others:
    mov eax, [T + SB_BLOCKS + B_X0 + r11 * 4]
    cmp eax, [T + SCRATCH + 548]
    jg .sp_outer_next
    vpbroadcastd ymm12, [T + SB_BLOCKS + B_X0 + rbp * 4]
    vpbroadcastd ymm13, [T + SB_BLOCKS + B_Y0 + rbp * 4]
    vpbroadcastd ymm14, [T + SB_BLOCKS + B_X1 + rbp * 4]
    vpbroadcastd ymm15, [T + SB_BLOCKS + B_Y1 + rbp * 4]
    OVERLAP r12d, T + SB_BLOCKS + r11 * 4, ymm12, ymm13, ymm14, ymm15, 255
    jz .sp_others_next
.sp_pair:
    tzcnt edi, r12d
    blsr r12d, r12d
    add edi, r11d
    mov edi, [T + SB_ORIG + rdi * 4]
    mov eax, [T + SCRATCH + 544]
    vpbroadcastd ymm8, [rbx + rdi * 4 + B_X0]
    vpbroadcastd ymm9, [rbx + rdi * 4 + B_Y0]
    vpbroadcastd ymm10, [rbx + rdi * 4 + B_X1]
    vpbroadcastd ymm11, [rbx + rdi * 4 + B_Y1]
    vmovdqa ymm4, [T + SCRATCH + 576]
    vpcmpgtd ymm4, ymm4, ymm10
    vpcmpgtd ymm5, ymm8, [T + SCRATCH + 608]
    vmovdqa ymm6, [T + SCRATCH + 640]
    vpcmpgtd ymm6, ymm6, ymm11
    vpcmpgtd ymm7, ymm9, [T + SCRATCH + 672]
    vpor ymm4, ymm4, ymm5
    vpor ymm6, ymm6, ymm7
    vpor ymm4, ymm4, ymm6
    vmovmskps r13d, ymm4
    xor r13d, 255
    vmovdqa ymm4, [T + SCRATCH + 704]
    vpcmpgtd ymm4, ymm4, ymm10
    vpcmpgtd ymm5, ymm8, [T + SCRATCH + 736]
    vmovdqa ymm6, [T + SCRATCH + 768]
    vpcmpgtd ymm6, ymm6, ymm11
    vpcmpgtd ymm7, ymm9, [T + SCRATCH + 800]
    vpor ymm4, ymm4, ymm5
    vpor ymm6, ymm6, ymm7
    vpor ymm4, ymm4, ymm6
    vmovmskps ecx, ymm4
    xor ecx, 255
    shl ecx, 8
    or r13d, ecx
    and r13d, [rbx + rax * 4 + B_MASK]
    jz .sp_pair_next
    mov ecx, [rbx + rdi * 4 + B_MASK]
    mov [T + SCRATCH + 552], ecx
    mov r14d, edi
    shl r14d, 4
    vmovdqu ymm0, [r8 + r14 * 4]
    vmovdqu ymm1, [r8 + r14 * 4 + 4]
    vmovdqu ymm2, [r9 + r14 * 4]
    vmovdqu ymm3, [r9 + r14 * 4 + 4]
    vpminsd ymm4, ymm0, ymm1
    vpmaxsd ymm5, ymm0, ymm1
    vpminsd ymm6, ymm2, ymm3
    vpmaxsd ymm7, ymm2, ymm3
    vmovdqa [T + SCRATCH + 256], ymm4
    vmovdqa [T + SCRATCH + 288], ymm5
    vmovdqa [T + SCRATCH + 320], ymm6
    vmovdqa [T + SCRATCH + 352], ymm7
    vmovdqu ymm0, [r8 + r14 * 4 + 32]
    vmovdqu ymm1, [r8 + r14 * 4 + 36]
    vmovdqu ymm2, [r9 + r14 * 4 + 32]
    vmovdqu ymm3, [r9 + r14 * 4 + 36]
    vpminsd ymm4, ymm0, ymm1
    vpmaxsd ymm5, ymm0, ymm1
    vpminsd ymm6, ymm2, ymm3
    vpmaxsd ymm7, ymm2, ymm3
    vmovdqa [T + SCRATCH + 384], ymm4
    vmovdqa [T + SCRATCH + 416], ymm5
    vmovdqa [T + SCRATCH + 448], ymm6
    vmovdqa [T + SCRATCH + 480], ymm7
.sp_edge:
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
    vpcmpgtd ymm4, ymm8, [T + SCRATCH + 288]
    vmovdqa ymm0, [T + SCRATCH + 256]
    vpcmpgtd ymm0, ymm0, ymm10
    vpor ymm4, ymm4, ymm0
    vmovdqa ymm1, [T + SCRATCH + 320]
    vpcmpgtd ymm1, ymm1, ymm11
    vpcmpgtd ymm2, ymm9, [T + SCRATCH + 352]
    vpor ymm1, ymm1, ymm2
    vpor ymm4, ymm4, ymm1
    vmovmskps edx, ymm4
    xor edx, 255
    vpcmpgtd ymm4, ymm8, [T + SCRATCH + 416]
    vmovdqa ymm0, [T + SCRATCH + 384]
    vpcmpgtd ymm0, ymm0, ymm10
    vpor ymm4, ymm4, ymm0
    vmovdqa ymm1, [T + SCRATCH + 448]
    vpcmpgtd ymm1, ymm1, ymm11
    vpcmpgtd ymm2, ymm9, [T + SCRATCH + 480]
    vpor ymm1, ymm1, ymm2
    vpor ymm4, ymm4, ymm1
    vmovmskps ecx, ymm4
    xor ecx, 255
    shl ecx, 8
    or edx, ecx
    and edx, [T + SCRATCH + 552]
    lea ecx, [rax + 1]
    sub ecx, r14d
    cmp ecx, 17
    ja .sp_tested
    je .sp_adj_prev
    mov edi, -2
    shl edi, cl
    and edx, edi
    jmp .sp_tested
.sp_adj_prev:
    and edx, 0x7FFF
.sp_tested:
    test edx, edx
    jz .sp_enext
    call test_edges
.sp_enext:
    test r13d, r13d
    jnz .sp_edge
.sp_pair_next:
    test r12d, r12d
    jnz .sp_pair
.sp_others_next:
    add r11d, 8
    cmp r11d, r10d
    jb .sp_others
.sp_outer_next:
    inc ebp
    cmp ebp, r10d
    jb .sp_outer
    ret
.linear_start:
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    xor ebp, ebp
.outer:
    cmp dword [rbx + rbp * 4 + B_MASK], 0
    je .outer_next
    mov esi, ebp
    shl esi, 4
    mov r11d, ebp
    mov edx, [rbx + rbp * 4 + B_MASK]
    cmp edx, 3
    jbe .monotone
%macro MONOTONE 1
    vmovdqu ymm0, [%1 + rsi * 4]
    vmovdqu ymm1, [%1 + rsi * 4 + 4]
    vmovdqu ymm2, [%1 + rsi * 4 + 32]
    vmovdqu ymm3, [%1 + rsi * 4 + 36]
    vpcmpgtd ymm4, ymm0, ymm1
    vpcmpgtd ymm5, ymm2, ymm3
    vpcmpgtd ymm6, ymm1, ymm0
    vpcmpgtd ymm7, ymm3, ymm2
    vpackssdw ymm4, ymm4, ymm5
    vpackssdw ymm6, ymm6, ymm7
    vpermq ymm4, ymm4, 0xd8
    vpermq ymm6, ymm6, 0xd8
    vpacksswb ymm4, ymm4, ymm6
    vpermq ymm4, ymm4, 0xd8
    vpmovmskb eax, ymm4
    andn ecx, eax, edx
    jz .monotone
    shr eax, 16
    andn ecx, eax, edx
    jz .monotone
%endmacro
    MONOTONE r8
    MONOTONE r9
    jmp .compare
.monotone:
    inc r11d
    cmp r11d, r10d
    jae .outer_next
.compare:
    mov ecx, r11d
    and r11d, -8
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
    mov ecx, [rbx + rdi * 4 + B_MASK]
    mov [T + SCRATCH + 552], ecx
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
    and edx, [T + SCRATCH + 552]
    lea ecx, [rax + 1]
    sub ecx, r14d
    js .tested
    mov edi, -2
    shl edi, cl
    and edx, edi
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
