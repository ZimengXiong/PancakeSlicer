%define VB 32
%assign lane_i 0
%rep 10
%define V%[lane_i] ymm%[lane_i]
%assign lane_i lane_i + 1
%endrep
%define MOVEU vmovdqu
%define MOVE vmovdqa
%macro SORT_CONSTANTS 0
    vmovdqu ymm15, [reverse_dwords]
%endmacro

%define LOWER vpminud
%define UPPER vpmaxud
%macro REVERSE 2
    vpermd %1, ymm15, %2
%endmacro
%macro EXCHANGE 2
    LOWER ymm10, %1, V9
    UPPER V9, %1, V9
    vpblendd %1, ymm10, V9, %2
%endmacro
%macro SORT_LANES 1
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, 0xAA
    vpshufd V9, %1, 0x1B
    EXCHANGE %1, 0xCC
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, 0xAA
    vpermd V9, ymm15, %1
    EXCHANGE %1, 0xF0
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, 0xCC
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, 0xAA
%endmacro
%macro MERGE_LANES 1
    vperm2i128 V9, %1, %1, 1
    EXCHANGE %1, 0xF0
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, 0xCC
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, 0xAA
%endmacro
sort_positions:
    SORT_LINES 4, pad_dwords, eax, ecx

%unmacro REVERSE 2
%unmacro SORT_LANES 1
%unmacro MERGE_LANES 1
%unmacro EXCHANGE 2
%define LOWER vminpd
%define UPPER vmaxpd
%macro REVERSE 2
    vpermpd %1, %2, 0x1B
%endmacro
%macro EXCHANGE 2
    LOWER ymm10, %1, V9
    UPPER V9, %1, V9
    vblendpd %1, ymm10, V9, %2
%endmacro
%macro SORT_LANES 1
    vpermilpd V9, %1, 5
    EXCHANGE %1, 10
    vpermpd V9, %1, 0x1B
    EXCHANGE %1, 12
    vpermilpd V9, %1, 5
    EXCHANGE %1, 10
%endmacro
%macro MERGE_LANES 1
    vpermpd V9, %1, 0x4E
    EXCHANGE %1, 12
    vpermilpd V9, %1, 5
    EXCHANGE %1, 10
%endmacro
sort_keys:
    SORT_LINES 8, pad_qwords, rax, rcx

%macro CROSS_EDGES_BODY 1
    vbroadcastsd ymm15, [T + TC.pitch]
    push r8
    push r11
    lea r11, [pack4]
    xor ecx, ecx
%%batch:
    mov eax, ebp
    sub eax, ecx
    mov edx, 4
    cmp eax, edx
    cmova eax, edx
    mov r8d, 15
    bzhi r8d, r8d, eax
    vcvtdq2pd ymm0, [rsi + EDGE_Q0 + rcx * 4]
    vcvtdq2pd ymm1, [rsi + EDGE_Q1 + rcx * 4]
    vcvtdq2pd ymm2, [rsi + EDGE_P0 + rcx * 4]
    vcvtdq2pd ymm3, [rsi + EDGE_P1 + rcx * 4]
    vsubpd ymm1, ymm1, ymm0
    vsubpd ymm3, ymm3, ymm2
    vdivpd ymm3, ymm3, ymm1
    vmovdqu xmm4, [rsi + EDGE_L0 + rcx * 4]
    vmovdqu xmm5, [rsi + EDGE_L1 + rcx * 4]
%if %1
    vmovdqu xmm8, [rsi + EDGE_ID + rcx * 4]
%endif
    vpminsd xmm6, xmm4, xmm5
    vpmaxsd xmm7, xmm4, xmm5
    vpsubd xmm9, xmm7, xmm6
    vpbroadcastd xmm10, [int_seven]
    vpcmpgtd xmm9, xmm9, xmm10
    vmovmskps edx, xmm9
    vpbroadcastd xmm14, [int_one]
    vpbroadcastd xmm13, [T + TC.jbase]
    and edx, r8d
    jnz %%long
%%short:
    vcvtdq2pd ymm10, xmm6
    vmulpd ymm10, ymm10, ymm15
    vsubpd ymm10, ymm10, ymm0
    vfmadd213pd ymm10, ymm3, ymm2
    vcvtpd2dq xmm10, ymm10
    vpsubd xmm11, xmm6, xmm13
%if %1
    vmovdqa xmm12, xmm8
%endif
    cmp r8d, 15
    je %%full
    mov eax, r8d
    shl eax, 4
    vmovdqu xmm9, [r11 + rax]
    vpermilps xmm10, xmm10, xmm9
    vpermilps xmm11, xmm11, xmm9
%if %1
    vpermilps xmm12, xmm12, xmm9
%endif
%%full:
    vmovdqu [r14 + r12 * 4], xmm10
    vmovdqu [r13 + r12 * 4], xmm11
%if %1
    vmovdqu [r9 + r12 * 4], xmm12
%endif
    popcnt eax, r8d
    add r12d, eax
    vpaddd xmm6, xmm6, xmm14
    vpcmpgtd xmm9, xmm7, xmm6
    vmovmskps eax, xmm9
    and r8d, eax
    jnz %%short
%%batch_next:
    add ecx, 4
    cmp ecx, ebp
    jb %%batch
    pop r11
    pop r8
    cmp r12d, SLOTS - 131072
    ja too_complex
    ret
%%long:
    vmovupd [T + SCRATCH], ymm0
    vmovupd [T + SCRATCH + 64], ymm2
    vmovupd [T + SCRATCH + 128], ymm3
    vmovdqu [T + SCRATCH + 192], xmm6
    vmovdqu [T + SCRATCH + 224], xmm7
%if %1
    vmovdqu [T + SCRATCH + 256], xmm8
%endif
    andn r8d, edx, r8d
%%span:
    tzcnt eax, edx
    blsr edx, edx
    vbroadcastsd ymm4, [T + SCRATCH + rax * 8]
    vbroadcastsd ymm5, [T + SCRATCH + 64 + rax * 8]
    vbroadcastsd ymm9, [T + SCRATCH + 128 + rax * 8]
    vpbroadcastd xmm1, [T + SCRATCH + 192 + rax * 4]
%if %1
    vpbroadcastd xmm12, [T + SCRATCH + 256 + rax * 4]
%endif
    mov ebx, [T + SCRATCH + 224 + rax * 4]
    sub ebx, [T + SCRATCH + 192 + rax * 4]
    vpaddd xmm1, xmm1, [iota]
    lea eax, [r12 + rbx]
    cmp eax, SLOTS - 131072
    ja too_complex
%%along:
    vcvtdq2pd ymm10, xmm1
    vmulpd ymm10, ymm10, ymm15
    vsubpd ymm10, ymm10, ymm4
    vfmadd213pd ymm10, ymm9, ymm5
    vcvtpd2dq xmm10, ymm10
    vpsubd xmm11, xmm1, xmm13
    vmovdqu [r14 + r12 * 4], xmm10
    vmovdqu [r13 + r12 * 4], xmm11
%if %1
    vmovdqu [r9 + r12 * 4], xmm12
%endif
    vpbroadcastd xmm11, [int_four]
    vpaddd xmm1, xmm1, xmm11
    add r12d, 4
    sub ebx, 4
    jg %%along
    add r12d, ebx
    test edx, edx
    jnz %%span
    test r8d, r8d
    jnz %%short
    jmp %%batch_next
%endmacro
cross_edges:
    CROSS_EDGES_BODY 1
cross_edges_plain:
    CROSS_EDGES_BODY 0

%macro GATHER_EDGES 0
    vmovdqu ymm0, [rdi + rcx * 4]
    vmovdqu ymm1, [rdi + rcx * 4 + 4]
    mov eax, edx
    sub eax, ecx
    mov ebx, 8
    cmp eax, ebx
    cmova eax, ebx
    mov ebx, 0xFF
    bzhi ebx, ebx, eax
    vpcmpeqd ymm2, ymm0, ymm1
    vmovmskps eax, ymm2
    andn eax, eax, ebx
    jz %%next
    vmovdqu ymm2, [r8 + rcx * 4]
    vmovdqu ymm3, [r8 + rcx * 4 + 4]
    vmovdqu ymm4, [r9 + rcx * 4]
    vmovdqu ymm5, [r9 + rcx * 4 + 4]
    cmp dword [T + TC.dir], 2
    jae %%axial
    vpbroadcastd ymm9, [int_bias]
    vpaddd ymm6, ymm2, ymm4
    vpaddd ymm7, ymm3, ymm5
    vpsubd ymm4, ymm4, ymm2
    vpsubd ymm5, ymm5, ymm3
    vpaddd ymm4, ymm4, ymm9
    vpaddd ymm5, ymm5, ymm9
    vmovdqa ymm2, ymm6
    vmovdqa ymm3, ymm7
%%axial:
    lea rbx, [pack8]
    vpmovzxbd ymm8, [rbx + rax * 8]
%assign reg 0
%rep 6
    vpermd ymm%[reg], ymm8, ymm%[reg]
%assign reg reg + 1
%endrep
    vmovdqu [rsi + EDGE_L0 + rbp * 4], ymm0
    vmovdqu [rsi + EDGE_L1 + rbp * 4], ymm1
    vmovdqu [r13 + rbp * 4], ymm2
    vmovdqu [r13 + EDGE_P1 - EDGE_P0 + rbp * 4], ymm3
    vmovdqu [r14 + rbp * 4], ymm4
    vmovdqu [r14 + EDGE_P1 - EDGE_P0 + rbp * 4], ymm5
    cmp dword [T + TC.plain], 0
    jne %%no_id
    SPLATD mm6, ecx
    vpaddd ymm6, ymm6, [iota]
    vpermd ymm6, ymm8, ymm6
    vmovdqu [rsi + EDGE_ID + rbp * 4], ymm6
%%no_id:
    popcnt eax, eax
    add ebp, eax
%%next:
    add ecx, 8
%endmacro
