%define EDGE_P0 0
%define EDGE_P1 1536
%define EDGE_Q0 3072
%define EDGE_Q1 4608
%define EDGE_L0 6144
%define EDGE_L1 7680
%define EDGE_ID 9216
%define EDGE_BATCH 256

%macro CROSS 2
    LOWER V8, %1, %2
    UPPER %2, %1, %2
    MOVE %1, V8
%endmacro
%macro CROSS_REV 2
    REVERSE V9, %2
    LOWER V8, %1, V9
    UPPER %2, %1, V9
    MOVE %1, V8
%endmacro
%macro MERGE2 2
    CROSS_REV %1, %2
    MERGE_LANES %1
    MERGE_LANES %2
%endmacro
%macro MERGE4 4
    REVERSE V9, %4
    REVERSE V8, %3
    UPPER %3, %1, V9
    LOWER %1, %1, V9
    UPPER %4, %2, V8
    LOWER %2, %2, V8
    CROSS %1, %2
    CROSS %3, %4
    MERGE_LANES %1
    MERGE_LANES %2
    MERGE_LANES %3
    MERGE_LANES %4
%endmacro
%macro TOGETHER4 4
    CROSS %1, %3
    CROSS %2, %4
    CROSS %1, %2
    CROSS %3, %4
    MERGE_LANES %1
    MERGE_LANES %2
    MERGE_LANES %3
    MERGE_LANES %4
%endmacro
%macro MERGE8 0
    REVERSE V9, V7
    REVERSE V8, V4
    UPPER V4, V0, V9
    LOWER V0, V0, V9
    UPPER V7, V3, V8
    LOWER V3, V3, V8
    REVERSE V9, V6
    REVERSE V8, V5
    UPPER V5, V1, V9
    LOWER V1, V1, V9
    UPPER V6, V2, V8
    LOWER V2, V2, V8
    TOGETHER4 V0, V1, V2, V3
    TOGETHER4 V4, V5, V6, V7
%endmacro
%macro TAKE_LANES 2
    MOVEU V%1, [r8 + %1 * VB]
    UPPER V%1, V%1, [rdx + %1 * VB]
%if %2
    SORT_LANES V%1
%endif
%endmacro

%macro SORT_LINES 4
    xor ebx, ebx
.next:
    mov ecx, [rdi + rbx * 4]
    mov eax, [rdi + rbx * 4 + 4]
    lea r8, [r10 + rcx * %1]
    lea r9, [r11 + rcx * %1]
    sub eax, ecx
    cmp eax, 2
    je .two
    jb .one
    neg rax
    lea rdx, [%2]
    lea rdx, [rdx + rax * %1]
    cmp eax, -(VB / %1)
    jl .more
    TAKE_LANES 0, 1
    MOVEU [r9], V0
.line_done:
    inc ebx
    cmp ebx, ebp
    jb .next
    ret
.one:
    test eax, eax
    jz .line_done
    mov %3, [r8]
    mov [r9], %3
    jmp .line_done
.two:
    mov %3, [r8]
    mov %4, [r8 + %1]
    cmp %3, %4
    jbe .in_order
    mov [r9], %4
    mov [r9 + %1], %3
    jmp .line_done
.in_order:
    mov [r9], %3
    mov [r9 + %1], %4
    jmp .line_done
.more:
    cmp eax, -(VB / %1 * 2)
    jl .quad
    TAKE_LANES 0, 1
    TAKE_LANES 1, 1
    MERGE2 V0, V1
    MOVEU [r9], V0
    MOVEU [r9 + VB], V1
    jmp .line_done
.quad:
    cmp eax, -(VB / %1 * 4)
    jl .oct
%assign lane_i 0
%rep 4
    TAKE_LANES lane_i, 1
%assign lane_i lane_i + 1
%endrep
    MERGE2 V0, V1
    MERGE2 V2, V3
    MERGE4 V0, V1, V2, V3
%assign lane_i 0
%rep 4
    MOVEU [r9 + lane_i * VB], V%[lane_i]
%assign lane_i lane_i + 1
%endrep
    jmp .line_done
.oct:
    cmp eax, -(VB / %1 * 8)
    jl .long
%assign lane_i 0
%rep 8
    TAKE_LANES lane_i, 1
%assign lane_i lane_i + 1
%endrep
    MERGE2 V0, V1
    MERGE2 V2, V3
    MERGE2 V4, V5
    MERGE2 V6, V7
    MERGE4 V0, V1, V2, V3
    MERGE4 V4, V5, V6, V7
    MERGE8
%assign lane_i 0
%rep 8
    MOVEU [r9 + lane_i * VB], V%[lane_i]
%assign lane_i lane_i + 1
%endrep
    jmp .line_done
.long:
    push rdi
    push r10
    push r11
    push rbx
    neg eax
    mov ecx, eax
    mov rsi, r8
    mov rdi, r9
    mov r8, r9
%if %1 == 8
    lea r9, [r8 + rax * 8]
    rep movsq
    call qsort_u64
    call insert_u64
%else
    lea r9, [r8 + rax * 4]
    rep movsd
    call qsort_u32
    call insert_u32
%endif
    pop rbx
    pop r11
    pop r10
    pop rdi
    SORT_CONSTANTS
    jmp .line_done
%endmacro

%ifdef AVX2
%include "src-avx2/sort.inc"
%else
%define VB 64
%assign lane_i 0
%rep 10
%define V%[lane_i] zmm%[lane_i]
%assign lane_i lane_i + 1
%endrep
%define MOVEU vmovdqu64
%define MOVE vmovdqa64
%macro SORT_CONSTANTS 0
    vmovdqu32 zmm16, [reverse_dwords]
    vmovdqu32 zmm17, [reverse_halves]
    vmovdqu64 zmm18, [reverse_qwords]
    mov eax, 0xAAAA
    kmovw k1, eax
    mov eax, 0xCCCC
    kmovw k2, eax
    mov eax, 0xF0F0
    kmovw k3, eax
    mov eax, 0xFF00
    kmovw k4, eax
%endmacro
%macro EXCHANGE 2
    LOWER V8, %1, V9
    UPPER V8{%2}, %1, V9
    MOVE %1, V8
%endmacro

%define LOWER vpminud
%define UPPER vpmaxud
%macro REVERSE 2
    vpermd %1, zmm16, %2
%endmacro
%macro SORT_LANES 1
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, k1
    vpshufd V9, %1, 0x1B
    EXCHANGE %1, k2
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, k1
    vpermd V9, zmm17, %1
    EXCHANGE %1, k3
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, k2
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, k1
    vpermd V9, zmm16, %1
    EXCHANGE %1, k4
    vshufi32x4 V9, %1, %1, 0xB1
    EXCHANGE %1, k3
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, k2
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, k1
%endmacro
%macro MERGE_LANES 1
    vshufi64x2 V9, %1, %1, 0x4E
    EXCHANGE %1, k4
    vshufi32x4 V9, %1, %1, 0xB1
    EXCHANGE %1, k3
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, k2
    vpshufd V9, %1, 0xB1
    EXCHANGE %1, k1
%endmacro
sort_positions:
    SORT_LINES 4, pad_dwords, eax, ecx

%unmacro REVERSE 2
%unmacro SORT_LANES 1
%unmacro MERGE_LANES 1
%define LOWER vpminuq
%define UPPER vpmaxuq
%macro REVERSE 2
    vpermq %1, zmm18, %2
%endmacro
%macro SORT_LANES 1
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, k1
    vpermq V9, %1, 0x1B
    EXCHANGE %1, k2
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, k1
    vpermq V9, zmm18, %1
    EXCHANGE %1, k3
    vpermq V9, %1, 0x4E
    EXCHANGE %1, k2
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, k1
%endmacro
%macro MERGE_LANES 1
    vshufi64x2 V9, %1, %1, 0x4E
    EXCHANGE %1, k3
    vpermq V9, %1, 0x4E
    EXCHANGE %1, k2
    vpshufd V9, %1, 0x4E
    EXCHANGE %1, k1
%endmacro
sort_keys:
    SORT_LINES 8, pad_qwords, rax, rcx

%macro PACK 3
    vpcompressd ymm%1{k1}{z}, ymm%1
    vmovdqu [%2 + r12 * 4], ymm%1
%endmacro
%macro CROSS_EDGES_BODY 1
    vbroadcastsd zmm24, [T + TC.pitch]
    vpbroadcastd ymm23, [T + TC.jbase]
    vpbroadcastd ymm22, [int_one]
    vpbroadcastd ymm21, [int_eight]
    vmovdqu32 ymm20, [iota]
    vpbroadcastd ymm19, [int_twelve]
    xor ecx, ecx
%%batch:
    mov eax, ebp
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFF
    bzhi edx, edx, eax
    kmovb k1, edx
    vcvtdq2pd zmm0, [rsi + EDGE_Q0 + rcx * 4]
    vcvtdq2pd zmm1, [rsi + EDGE_Q1 + rcx * 4]
    vcvtdq2pd zmm2, [rsi + EDGE_P0 + rcx * 4]
    vcvtdq2pd zmm3, [rsi + EDGE_P1 + rcx * 4]
    vsubpd zmm1, zmm1, zmm0
    vsubpd zmm3, zmm3, zmm2
    vdivpd zmm3, zmm3, zmm1
    vmovdqu ymm4, [rsi + EDGE_L0 + rcx * 4]
    vmovdqu ymm5, [rsi + EDGE_L1 + rcx * 4]
%if %1
    vmovdqu ymm8, [rsi + EDGE_ID + rcx * 4]
%endif
    vpminsd ymm6, ymm4, ymm5
    vpmaxsd ymm7, ymm4, ymm5
    vpsubd ymm9, ymm7, ymm6
    vpcmpud k2{k1}, ymm9, ymm19, 5
    kortestb k2, k2
    jnz %%long
%%short:
    vcvtdq2pd zmm10, ymm6
    vmulpd zmm10, zmm10, zmm24
    vsubpd zmm10, zmm10, zmm0
    vfmadd213pd zmm10, zmm3, zmm2
    vcvtpd2dq ymm10, zmm10
    vpsubd ymm11, ymm6, ymm23
%if %1
    vmovdqa ymm12, ymm8
%endif
    kmovb eax, k1
    cmp eax, 0xFF
    je %%full
    vpcompressd ymm10{k1}{z}, ymm10
    vpcompressd ymm11{k1}{z}, ymm11
%if %1
    vpcompressd ymm12{k1}{z}, ymm12
%endif
%%full:
    vmovdqu [r14 + r12 * 4], ymm10
    vmovdqu [r13 + r12 * 4], ymm11
%if %1
    vmovdqu [r9 + r12 * 4], ymm12
%endif
    popcnt eax, eax
    add r12d, eax
    vpaddd ymm6, ymm6, ymm22
    vpcmpd k1{k1}, ymm6, ymm7, LT
    kortestb k1, k1
    jnz %%short
%%batch_next:
    add ecx, 8
    cmp ecx, ebp
    jb %%batch
    cmp r12d, SLOTS - 131072
    ja too_complex
    ret
%%long:
    vmovupd [T + SCRATCH], zmm0
    vmovupd [T + SCRATCH + 64], zmm2
    vmovupd [T + SCRATCH + 128], zmm3
    vmovdqu [T + SCRATCH + 192], ymm6
    vmovdqu [T + SCRATCH + 224], ymm7
%if %1
    vmovdqu [T + SCRATCH + 256], ymm8
%endif
    kmovb edx, k2
    kandnb k1, k2, k1
%%span:
    tzcnt eax, edx
    blsr edx, edx
    vbroadcastsd zmm25, [T + SCRATCH + rax * 8]
    vbroadcastsd zmm26, [T + SCRATCH + 64 + rax * 8]
    vbroadcastsd zmm27, [T + SCRATCH + 128 + rax * 8]
    vpbroadcastd ymm28, [T + SCRATCH + 192 + rax * 4]
%if %1
    vpbroadcastd ymm12, [T + SCRATCH + 256 + rax * 4]
%endif
    mov ebx, [T + SCRATCH + 224 + rax * 4]
    sub ebx, [T + SCRATCH + 192 + rax * 4]
    vpaddd ymm28, ymm28, ymm20
    lea eax, [r12 + rbx]
    cmp eax, SLOTS - 131072
    ja too_complex
%%along:
    vcvtdq2pd zmm10, ymm28
    vmulpd zmm10, zmm10, zmm24
    vsubpd zmm10, zmm10, zmm25
    vfmadd213pd zmm10, zmm27, zmm26
    vcvtpd2dq ymm10, zmm10
    vpsubd ymm11, ymm28, ymm23
    vmovdqu [r14 + r12 * 4], ymm10
    vmovdqu [r13 + r12 * 4], ymm11
%if %1
    vmovdqu [r9 + r12 * 4], ymm12
%endif
    vpaddd ymm28, ymm28, ymm21
    add r12d, 8
    sub ebx, 8
    jg %%along
    add r12d, ebx
    test edx, edx
    jnz %%span
    kortestb k1, k1
    jnz %%short
    jmp %%batch_next
%endmacro
cross_edges:
    CROSS_EDGES_BODY 1
cross_edges_plain:
    CROSS_EDGES_BODY 0

%macro GATHER_EDGES 0
    vmovdqu32 zmm0, [rdi + rcx * 4]
    vmovdqu32 zmm1, [rdi + rcx * 4 + 4]
    mov eax, edx
    sub eax, ecx
    mov ebx, 16
    cmp eax, ebx
    cmova eax, ebx
    mov ebx, 0xFFFF
    bzhi ebx, ebx, eax
    kmovw k1, ebx
    vpcmpd k1{k1}, zmm0, zmm1, NE
    kortestw k1, k1
    jz %%next
    kmovw eax, k1
    popcnt eax, eax
    vmovdqu32 zmm2, [r8 + rcx * 4]
    vmovdqu32 zmm3, [r8 + rcx * 4 + 4]
    vmovdqu32 zmm4, [r9 + rcx * 4]
    vmovdqu32 zmm5, [r9 + rcx * 4 + 4]
    cmp dword [T + TC.dir], 2
    jae %%axial
    vpaddd zmm6, zmm2, zmm4
    vpaddd zmm7, zmm3, zmm5
    vpsubd zmm4, zmm4, zmm2
    vpsubd zmm5, zmm5, zmm3
    vpaddd zmm4, zmm4, zmm30
    vpaddd zmm5, zmm5, zmm30
    vmovdqa32 zmm2, zmm6
    vmovdqa32 zmm3, zmm7
%%axial:
%assign reg 0
%rep 6
    vpcompressd zmm%[reg]{k1}{z}, zmm%[reg]
%assign reg reg + 1
%endrep
    vmovdqu32 [rsi + EDGE_L0 + rbp * 4], zmm0
    vmovdqu32 [rsi + EDGE_L1 + rbp * 4], zmm1
    vmovdqu32 [r13 + rbp * 4], zmm2
    vmovdqu32 [r13 + EDGE_P1 - EDGE_P0 + rbp * 4], zmm3
    vmovdqu32 [r14 + rbp * 4], zmm4
    vmovdqu32 [r14 + EDGE_P1 - EDGE_P0 + rbp * 4], zmm5
    cmp dword [T + TC.plain], 0
    jne %%no_id
    vpbroadcastd zmm6, ecx
    vpaddd zmm6, zmm6, [iota]
    vpcompressd zmm6{k1}{z}, zmm6
    vmovdqu32 [rsi + EDGE_ID + rbp * 4], zmm6
%%no_id:
    add ebp, eax
%%next:
    add ecx, 16
%endmacro
%endif

hatch_keep:
    mov dword [T + TC.plain], 1
    call hatch.start
    mov ecx, [T + TC.nlines]
    add ecx, [T + TC.ncross]
    lea ecx, [rcx * 4 + 12 + 512 + 63]
    and ecx, -64
    call reserve
    mov [T + TC.kept], rdi
    mov eax, [T + TC.jbase]
    mov [rdi], eax
    mov ecx, [T + TC.nlines]
    mov [rdi + 4], ecx
    lea rsi, [T + LINE_FIRST]
    add rdi, 8
    inc ecx
    lea r11, [rdi + rcx * 4]
    COPY_WORDS
    call hatch.finish
    mov rax, [T + TC.kept]
    ret

hatch_cells:
    mov dword [T + TC.plain], 1
    jmp hatch.cross

hatch_sorted:
    mov dword [T + TC.plain], 1
    call hatch.start
    lea r11, [T + CROSS_SORT]
    jmp hatch.finish

hatch:
    mov dword [T + TC.plain], 0
    call .start
    lea r11, [T + CROSS_SORT]
    jmp .finish
.start:
    call .cross
    jmp .tally
.cross:
    mov [T + TC.dir], eax
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    mov [T + TC.save + 112], r12d
    lea rdi, [T + LEVEL]
    vmovsd FP_SRC, [line_inverse]
    mov rcx, [line_step_d]
    cmp eax, 2
    jb .pitch
    vmovsd FP_SRC, [axis_inverse]
    mov rcx, [axis_step_d]
    cmp eax, 4
    jb .pitch
    vmovsd FP_SRC, [cell_inv]
    mov rcx, [cell_units]
.pitch:
    cmp dword [T + TC.pass], 2
    jne .chosen
    vmovsd FP_SRC, [sample_inv]
    mov rcx, [sample_pitch]
.chosen:
    mov [T + TC.pitch], rcx
%ifdef AVX2
%include "src-avx2/hatch.inc"
%else
    vbroadcastsd zmm31, xmm31
    vpbroadcastd ymm30, [int_bias]
    neg eax
    vpbroadcastd ymm29, eax
    mov dword [T + TC.ncross], 0
    mov dword [T + TC.nlines], 0
    test r12d, r12d
    jnz .some
    mov dword [T + TC.jbase], 0
    lea rax, [T + LINE_FIRST]
    mov qword [rax], 0
    ret
.some:
    vpbroadcastd ymm28, [int_max]
    vpbroadcastd ymm27, [int_min]
    xor ebx, ebx
.level_contour:
    mov ecx, [r10 + rbx * 4]
    mov edx, [r11 + rbx * 4]
    add edx, ecx
.level:
    vmovdqu ymm0, [r8 + rcx * 4]
    vmovdqu ymm1, [r9 + rcx * 4]
    vpaddd ymm3, ymm1, ymm0
    vpsubd ymm2, ymm1, ymm0
    vpaddd ymm2, ymm2, ymm30
    vpmovd2m k1, ymm29
    vmovdqa32 ymm2{k1}, ymm3
    cmp dword [T + TC.dir], 2
    jb .diagonal
    vmovdqa ymm2, ymm1
    cmp dword [T + TC.dir], 3
    jne .diagonal
    vmovdqa ymm2, ymm0
.diagonal:
    vcvtdq2pd zmm2, ymm2
    vmulpd zmm2, zmm2, zmm31
    vrndscalepd zmm2, zmm2, 10
    vcvttpd2dq ymm2, zmm2
    vmovdqu [rdi + rcx * 4], ymm2
    mov eax, edx
    sub eax, ecx
    mov esi, 8
    cmp eax, esi
    cmova eax, esi
    mov esi, 0xFF
    bzhi esi, esi, eax
    kmovb k2, esi
    vpminsd ymm28{k2}, ymm28, ymm2
    vpmaxsd ymm27{k2}, ymm27, ymm2
    add ecx, 8
    cmp ecx, edx
    jbe .level
    inc ebx
    cmp ebx, r12d
    jb .level_contour
    vextracti32x4 xmm0, ymm28, 1
    vpminsd xmm0, xmm0, xmm28
    vpshufd xmm1, xmm0, 0x4E
    vpminsd xmm0, xmm0, xmm1
    vpshufd xmm1, xmm0, 0xB1
    vpminsd xmm0, xmm0, xmm1
    vmovd r14d, xmm0
    vextracti32x4 xmm0, ymm27, 1
    vpmaxsd xmm0, xmm0, xmm27
    vpshufd xmm1, xmm0, 0x4E
    vpmaxsd xmm0, xmm0, xmm1
    vpshufd xmm1, xmm0, 0xB1
    vpmaxsd xmm0, xmm0, xmm1
%endif
    vmovd eax, xmm0
    mov [T + TC.jbase], r14d
    sub eax, r14d
    mov [T + TC.nlines], eax
    cmp eax, LINES - 32
    ja too_complex

%ifndef AVX2
    vpbroadcastd zmm30, [int_bias]
%endif
    lea rsi, [T + EDGES]
    lea r13, [rsi + EDGE_P0]
    lea r14, [rsi + EDGE_Q0]
    test dword [T + TC.dir], 1
    jz .aligned
    xchg r13, r14
.aligned:
    mov dword [T + TC.ncross], 0
    xor ebp, ebp
    mov dword [T + TC.save + 116], 0
.contour:
    mov eax, [T + TC.save + 116]
    mov ecx, [r10 + rax * 4]
    mov edx, [r11 + rax * 4]
    add edx, ecx
.scan:
    GATHER_EDGES
    cmp ebp, EDGE_BATCH
    jb .scan_next
    call .flush
.scan_next:
    cmp ecx, edx
    jb .scan
    mov eax, [T + TC.save + 116]
    inc eax
    mov [T + TC.save + 116], eax
    cmp eax, [T + TC.save + 112]
    jb .contour
    test ebp, ebp
    jz .crossed
    call .flush
.crossed:
    ret
.tally:
    mov eax, [T + TC.nlines]
    lea rsi, [T + LINE_COUNT]
    lea ecx, [rax + 16]
    shr ecx, 4
    ZERO64
.clear:
    CLEAR64 rsi
    add rsi, 64
    dec ecx
    jns .clear
    lea r8, [T + CROSS_LINE]
    lea rsi, [T + LINE_COUNT]
    mov ebp, [T + TC.ncross]
    xor ecx, ecx
    test ebp, ebp
    jz .counted
.count:
    mov eax, [r8 + rcx * 4]
    inc dword [rsi + rax * 4]
    inc ecx
    cmp ecx, ebp
    jb .count
.counted:
    lea rdi, [T + LINE_FIRST]
    mov edx, [T + TC.nlines]
    xor eax, eax
    xor ecx, ecx
.prefix:
    mov [rdi + rcx * 4], eax
    mov r8d, [rsi + rcx * 4]
    mov [rsi + rcx * 4], eax
    add eax, r8d
    inc ecx
    cmp ecx, edx
    jbe .prefix
    ret

.flush:
    push rcx
    push rdx
    push r9
    push r13
    push r14
    mov r12d, [T + TC.ncross]
    lea r13, [T + CROSS_LINE]
    lea r14, [T + CROSS_POS]
    cmp dword [T + TC.plain], 0
    jne .flush_plain
    lea r9, [T + CROSS_EDGE]
    call cross_edges
    jmp .flush_done
.flush_plain:
    call cross_edges_plain
.flush_done:
    mov [T + TC.ncross], r12d
    xor ebp, ebp
    pop r14
    pop r13
    pop r9
    pop rdx
    pop rcx
    ret

.finish:
    mov ebp, [T + TC.ncross]
    test ebp, ebp
    jz .sorted
    lea r8, [T + CROSS_LINE]
    lea r9, [T + CROSS_POS]
    lea r10, [T + CROSS_KEY]
    lea rsi, [T + LINE_COUNT]
    lea rdi, [T + LINE_FIRST]
    xor ecx, ecx
    cmp dword [T + TC.plain], 0
    je .keys
.scatter:
    mov eax, [r8 + rcx * 4]
    mov edx, [r9 + rcx * 4]
    mov ebx, [rsi + rax * 4]
    mov [r10 + rbx * 4], edx
    inc ebx
    mov [rsi + rax * 4], ebx
    inc ecx
    cmp ecx, ebp
    jb .scatter
    mov ebp, [T + TC.nlines]
    SORT_CONSTANTS
    jmp sort_positions
.keys:
    lea r13, [T + CROSS_EDGE]
.scatter_keys:
    mov eax, [r8 + rcx * 4]
    mov edx, [r9 + rcx * 4]
    mov r12d, [r13 + rcx * 4]
    shl rdx, 32
    or rdx, r12
    mov ebx, [rsi + rax * 4]
    mov [r10 + rbx * 8], rdx
    inc ebx
    mov [rsi + rax * 4], ebx
    inc ecx
    cmp ecx, ebp
    jb .scatter_keys
    mov ebp, [T + TC.nlines]
    SORT_CONSTANTS
    jmp sort_keys
.sorted:
    ret

insert_u64:
    lea rsi, [r8 + 8]
.insert:
    cmp rsi, r9
    jae .sorted
    mov rax, [rsi]
    mov rcx, rsi
.shift:
    mov rdx, [rcx - 8]
    cmp rdx, rax
    jbe .place
    mov [rcx], rdx
    sub rcx, 8
    cmp rcx, r8
    jne .shift
.place:
    mov [rcx], rax
    add rsi, 8
    jmp .insert
.sorted:
    ret

insert_u32:
    lea rsi, [r8 + 4]
.insert:
    cmp rsi, r9
    jae .sorted
    mov eax, [rsi]
    mov rcx, rsi
.shift:
    mov edx, [rcx - 4]
    cmp edx, eax
    jbe .place
    mov [rcx], edx
    sub rcx, 4
    cmp rcx, r8
    jne .shift
.place:
    mov [rcx], eax
    add rsi, 4
    jmp .insert
.sorted:
    ret

qsort_u64:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    mov rsi, r8
    lea rdx, [r9 - 8]
    lea r11, [T + SCRATCH + 512]
    mov rbp, r11
.part:
    mov rax, rdx
    sub rax, rsi
    cmp rax, 16 * 8
    jbe .pop
    shr rax, 4
    lea rcx, [rsi + rax * 8]
    mov r12, [rsi]
    mov r13, [rcx]
    mov r14, [rdx]
    cmp r12, r13
    jbe .m1
    xchg r12, r13
.m1:
    cmp r12, r14
    jbe .m2
    xchg r12, r14
.m2:
    cmp r13, r14
    jbe .m3
    xchg r13, r14
.m3:
    mov [rsi], r12
    mov [rcx], r13
    mov [rdx], r14
    mov r12, r13
    mov rcx, rsi
    mov r13, rdx
.inc:
    add rcx, 8
    mov rax, [rcx]
    cmp rax, r12
    jb .inc
.dec:
    sub r13, 8
    mov rbx, [r13]
    cmp rbx, r12
    ja .dec
    cmp rcx, r13
    jae .split
    mov [rcx], rbx
    mov [r13], rax
    jmp .inc
.split:
    lea r14, [r13 + 8]
    mov rax, r13
    sub rax, rsi
    mov rcx, rdx
    sub rcx, r14
    cmp rax, rcx
    jb .left_smaller
    cmp rax, 16 * 8
    jbe .go_right
    mov [r11], rsi
    mov [r11 + 8], r13
    add r11, 16
.go_right:
    mov rsi, r14
    jmp .part
.left_smaller:
    cmp rcx, 16 * 8
    jbe .go_left
    mov [r11], r14
    mov [r11 + 8], rdx
    add r11, 16
.go_left:
    mov rdx, r13
    jmp .part
.pop:
    cmp r11, rbp
    je .qdone
    sub r11, 16
    mov rsi, [r11]
    mov rdx, [r11 + 8]
    jmp .part
.qdone:
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret

qsort_u32:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    mov rsi, r8
    lea rdx, [r9 - 4]
    lea r11, [T + SCRATCH + 512]
    mov rbp, r11
.part:
    mov rax, rdx
    sub rax, rsi
    cmp rax, 16 * 4
    jbe .pop
    shr rax, 3
    lea rcx, [rsi + rax * 4]
    mov r12d, [rsi]
    mov r13d, [rcx]
    mov r14d, [rdx]
    cmp r12d, r13d
    jbe .m1
    xchg r12, r13
.m1:
    cmp r12d, r14d
    jbe .m2
    xchg r12, r14
.m2:
    cmp r13d, r14d
    jbe .m3
    xchg r13, r14
.m3:
    mov [rsi], r12d
    mov [rcx], r13d
    mov [rdx], r14d
    mov r12, r13
    mov rcx, rsi
    mov r13, rdx
.inc:
    add rcx, 4
    mov eax, [rcx]
    cmp eax, r12d
    jb .inc
.dec:
    sub r13, 4
    mov ebx, [r13]
    cmp ebx, r12d
    ja .dec
    cmp rcx, r13
    jae .split
    mov [rcx], ebx
    mov [r13], eax
    jmp .inc
.split:
    lea r14, [r13 + 4]
    mov rax, r13
    sub rax, rsi
    mov rcx, rdx
    sub rcx, r14
    cmp rax, rcx
    jb .left_smaller
    cmp rax, 16 * 4
    jbe .go_right
    mov [r11], rsi
    mov [r11 + 8], r13
    add r11, 16
.go_right:
    mov rsi, r14
    jmp .part
.left_smaller:
    cmp rcx, 16 * 4
    jbe .go_left
    mov [r11], r14
    mov [r11 + 8], rdx
    add r11, 16
.go_left:
    mov rdx, r13
    jmp .part
.pop:
    cmp r11, rbp
    je .qdone
    sub r11, 16
    mov rsi, [r11]
    mov rdx, [r11 + 8]
    jmp .part
.qdone:
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret

