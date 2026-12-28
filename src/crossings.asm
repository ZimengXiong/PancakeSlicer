%ifdef AVX2
%include "src-avx2/crossings.inc"
%else
%macro LANE_BOX 5
    vmovdqu32 zmm0, [r8 + %1 * 4]
    vmovdqu32 zmm1, [r8 + %1 * 4 + 4]
    vmovdqu32 zmm2, [r9 + %1 * 4]
    vmovdqu32 zmm3, [r9 + %1 * 4 + 4]
    vpminsd zmm%2, zmm0, zmm1
    vpmaxsd zmm%3, zmm0, zmm1
    vpminsd zmm%4, zmm2, zmm3
    vpmaxsd zmm%5, zmm2, zmm3
%endmacro

%macro LOAD_HALF 5
    mov eax, [%1]
    mov ecx, [%1 + 4]
    mov edx, [%1 + 16]
    mov edi, [%1 + 20]
    vmovq xmm%2, [r8 + rax * 4]
    vmovhps xmm%2, xmm%2, [r8 + rcx * 4]
    vmovq xmm%4, [r8 + rdx * 4]
    vmovhps xmm%4, xmm%4, [r8 + rdi * 4]
    vmovq xmm%3, [r9 + rax * 4]
    vmovhps xmm%3, xmm%3, [r9 + rcx * 4]
    vmovq xmm%5, [r9 + rdx * 4]
    vmovhps xmm%5, xmm%5, [r9 + rdi * 4]
    vinserti128 ymm%2, ymm%2, xmm%4, 1
    vinserti128 ymm%3, ymm%3, xmm%5, 1
%endmacro

%macro LOAD_ENDS 5
    LOAD_HALF %1, 0, 1, 4, 5
    LOAD_HALF %1 + 8, 2, 3, 4, 5
    vshufps ymm4, ymm0, ymm2, 0x88
    vshufps ymm5, ymm0, ymm2, 0xDD
    vcvtdq2pd zmm%2, ymm4
    vcvtdq2pd zmm%3, ymm5
    vshufps ymm4, ymm1, ymm3, 0x88
    vshufps ymm5, ymm1, ymm3, 0xDD
    vcvtdq2pd zmm%4, ymm4
    vcvtdq2pd zmm%5, ymm5
%endmacro

%macro TURN 2
    valignd zmm8, zmm4, zmm4, %1
    valignd zmm9, zmm5, zmm5, %1
    valignd zmm10, zmm6, zmm6, %1
    valignd zmm11, zmm7, zmm7, %1
    vpcmpd %2, zmm4, zmm9, LE
    vpcmpd %2{%2}, zmm8, zmm5, LE
    vpcmpd %2{%2}, zmm6, zmm11, LE
    vpcmpd %2{%2}, zmm10, zmm7, LE
%endmacro

%macro PUT_LOOPS 3
    kmovq rax, %1
    popcnt rax, rax
    vpcompressb zmm0{%1}{z}, zmm%2
    vpcompressb zmm1{%1}{z}, zmm%3
    vpmovzxbd zmm2, xmm0
    vpmovzxbd zmm3, xmm1
    vpaddd zmm2, zmm2, zmm12
    vpaddd zmm3, zmm3, zmm12
    vmovdqu32 [T + MEET_I + r14 * 4], zmm2
    vmovdqu32 [T + MEET_J + r14 * 4], zmm3
    cmp eax, 16
    jbe %%placed
    vmovdqu64 [T + SCRATCH], zmm0
    vmovdqu64 [T + SCRATCH + 64], zmm1
    mov ecx, 16
%%more:
    lea edx, [r14 + rcx]
    vpmovzxbd zmm2, [T + SCRATCH + rcx]
    vpmovzxbd zmm3, [T + SCRATCH + 64 + rcx]
    vpaddd zmm2, zmm2, zmm12
    vpaddd zmm3, zmm3, zmm12
    vmovdqu32 [T + MEET_I + rdx * 4], zmm2
    vmovdqu32 [T + MEET_J + rdx * 4], zmm3
    add ecx, 16
    cmp ecx, eax
    jb %%more
%%placed:
    add r14d, eax
%endmacro

find_loops:
    mov r11d, [T + TC.nloops]
    test r11d, r11d
    jz .done
    lea r10, [turn_valid]
    vmovdqa32 zmm27, [half_turn]
    vmovdqa64 zmm26, [turn_first]
    vmovdqa64 zmm25, [turn_first + 64]
    vmovdqa64 zmm24, [turn_last]
    vmovdqa64 zmm23, [turn_last + 64]
    xor ebp, ebp
.block:
    mov edx, [T + LOOPS + rbp * 4]
    popcnt esi, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
    shl esi, 4
    add rsi, r10
    vpbroadcastd zmm12, edx
    LANE_BOX rdx, 4, 5, 6, 7
    TURN 2, k1
    TURN 3, k2
    TURN 4, k3
    TURN 5, k4
    kunpckwd k1, k2, k1
    kunpckwd k3, k4, k3
    kunpckdq k1, k3, k1
    kmovq k5, [rsi]
    kandq k1, k1, k5
    TURN 6, k2
    TURN 7, k3
    vpermd zmm8, zmm27, zmm4
    vpermd zmm9, zmm27, zmm5
    vpermd zmm10, zmm27, zmm6
    vpermd zmm11, zmm27, zmm7
    vpcmpd k4, zmm4, zmm9, LE
    vpcmpd k4{k4}, zmm8, zmm5, LE
    vpcmpd k4{k4}, zmm6, zmm11, LE
    vpcmpd k4{k4}, zmm10, zmm7, LE
    kunpckwd k2, k3, k2
    kunpckdq k2, k4, k2
    kmovq k5, [rsi + 8]
    kandq k2, k2, k5
    PUT_LOOPS k1, 26, 24
    PUT_LOOPS k2, 25, 23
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
    lea r10, [turn_valid]
    jmp .next

list_edges:
    xor esi, esi
    test r12d, r12d
    jz .done
.pair:
    mov eax, [T + PAIR_I + rsi * 4]
    mov edx, [T + PAIR_J + rsi * 4]
    kmovw k1, [rbx + rax * 4 + B_MASK]
    shl eax, 4
    LANE_BOX rax, 4, 5, 6, 7
    vpcmpd k1{k1}, zmm5, [rbx + rdx * 4 + B_X0]{1to16}, GE
    vpcmpd k1{k1}, zmm4, [rbx + rdx * 4 + B_X1]{1to16}, LE
    vpcmpd k1{k1}, zmm7, [rbx + rdx * 4 + B_Y0]{1to16}, GE
    vpcmpd k1{k1}, zmm6, [rbx + rdx * 4 + B_Y1]{1to16}, LE
    vpbroadcastd zmm8, eax
    vpaddd zmm8, zmm8, zmm31
    vpcompressd zmm8{k1}{z}, zmm8
    vpbroadcastd zmm9, edx
    kmovw eax, k1
    vmovdqu32 [T + EDGE_I + r13 * 4], zmm8
    vmovdqu32 [T + EDGE_J + r13 * 4], zmm9
    popcnt eax, eax
    add r13d, eax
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
    jmp .next

list_lanes:
    xor esi, esi
    test r13d, r13d
    jz .done
.edge:
    mov eax, [T + EDGE_I + rsi * 4]
    mov edx, [T + EDGE_J + rsi * 4]
    kmovw k1, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
    LANE_BOX rdx, 4, 5, 6, 7
    vpbroadcastd zmm8, [r8 + rax * 4]
    vpbroadcastd zmm9, [r8 + rax * 4 + 4]
    vpbroadcastd zmm10, [r9 + rax * 4]
    vpbroadcastd zmm11, [r9 + rax * 4 + 4]
    vpminsd zmm12, zmm8, zmm9
    vpmaxsd zmm13, zmm8, zmm9
    vpminsd zmm14, zmm10, zmm11
    vpmaxsd zmm15, zmm10, zmm11
    vpbroadcastd zmm16, edx
    vpbroadcastd zmm17, eax
    vpaddd zmm16, zmm16, zmm31
    vpsubd zmm18, zmm16, zmm17
    vpabsd zmm18, zmm18
    vpcmpd k1{k1}, zmm18, zmm30, NE
    vpcmpd k1{k1}, zmm13, zmm4, GE
    vpcmpd k1{k1}, zmm12, zmm5, LE
    vpcmpd k1{k1}, zmm15, zmm6, GE
    vpcmpd k1{k1}, zmm14, zmm7, LE
    vpcompressd zmm16{k1}{z}, zmm16
    kmovw eax, k1
    vmovdqu32 [T + MEET_I + r14 * 4], zmm17
    vmovdqu32 [T + MEET_J + r14 * 4], zmm16
    popcnt eax, eax
    add r14d, eax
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
    jmp .next

meet_batches:
    xor esi, esi
    test r11d, r11d
    jz .done
.order:
    vmovdqu32 zmm0, [T + MEET_I + rsi * 4]
    vmovdqu32 zmm1, [T + MEET_J + rsi * 4]
    vpminsd zmm2, zmm0, zmm1
    vpmaxsd zmm3, zmm0, zmm1
    vmovdqu32 [T + MEET_I + rsi * 4], zmm2
    vmovdqu32 [T + MEET_J + rsi * 4], zmm3
    add esi, 16
    cmp esi, r11d
    jb .order
    xor esi, esi
    mov r10d, [T + TC.nev]
.batch:
    LOAD_ENDS T + MEET_I + rsi * 4, 10, 11, 12, 13
    LOAD_ENDS T + MEET_J + rsi * 4, 14, 15, 16, 17
    vsubpd zmm0, zmm11, zmm10
    vsubpd zmm1, zmm13, zmm12
    vsubpd zmm2, zmm14, zmm10
    vsubpd zmm3, zmm15, zmm10
    vsubpd zmm4, zmm16, zmm12
    vsubpd zmm5, zmm17, zmm12
    vmulpd zmm6, zmm0, zmm4
    vmulpd zmm7, zmm0, zmm5
    vfnmadd231pd zmm6, zmm1, zmm2
    vfnmadd231pd zmm7, zmm1, zmm3
    vsubpd zmm8, zmm15, zmm14
    vsubpd zmm9, zmm17, zmm16
    vsubpd zmm11, zmm11, zmm14
    vsubpd zmm13, zmm13, zmm16
    vmulpd zmm18, zmm8, zmm4
    vmulpd zmm19, zmm8, zmm13
    vfmsub231pd zmm18, zmm9, zmm2
    vfnmadd231pd zmm19, zmm9, zmm11
    vcmppd k1, zmm6, zmm29, 14
    vcmppd k2, zmm7, zmm29, 14
    vcmppd k3, zmm18, zmm29, 14
    vcmppd k4, zmm19, zmm29, 14
    vcmppd k5, zmm3, zmm29, 0
    vcmppd k5{k5}, zmm5, zmm29, 0
    kxorb k1, k1, k2
    kxorb k3, k3, k4
    kandnb k5, k5, k7
    kandb k1, k1, k3
    vpord zmm0, zmm6, zmm7
    vpternlogd zmm0, zmm18, zmm19, 0xFE
    vcmppd k2{k5}, zmm0, zmm29, 0
    kortestb k2, k2
    jz .apart
    mov dword [T + TC.errors], 1
.apart:
    kandb k1, k1, k5
    vmovdqu32 ymm20, [T + MEET_I + rsi * 4]
    vmovdqu32 ymm21, [T + MEET_J + rsi * 4]
    vpcompressd ymm20{k1}{z}, ymm20
    vpcompressd ymm21{k1}{z}, ymm21
    kmovb eax, k1
    vmovdqu32 [T + MEET_A + r10 * 4], ymm20
    vmovdqu32 [T + MEET_B + r10 * 4], ymm21
    popcnt eax, eax
    add r10d, eax
    add esi, 8
    cmp esi, r11d
    jb .batch
    cmp r10d, NODES - 2
    ja too_complex
    mov [T + TC.nev], r10d
.done:
    ret

%macro PLACE_BATCH 0
    LOAD_ENDS T + MEET_A + rsi * 4, 10, 11, 12, 13
    LOAD_ENDS T + MEET_B + rsi * 4, 14, 15, 16, 17
    vsubpd zmm0, zmm11, zmm10
    vsubpd zmm1, zmm13, zmm12
    vsubpd zmm2, zmm14, zmm10
    vsubpd zmm3, zmm15, zmm10
    vsubpd zmm4, zmm16, zmm12
    vsubpd zmm5, zmm17, zmm12
    vmulpd zmm6, zmm0, zmm4
    vmulpd zmm7, zmm0, zmm5
    vfnmadd231pd zmm6, zmm1, zmm2
    vfnmadd231pd zmm7, zmm1, zmm3
    vsubpd zmm8, zmm15, zmm14
    vsubpd zmm9, zmm17, zmm16
    vsubpd zmm2, zmm10, zmm14
    vsubpd zmm3, zmm11, zmm14
    vsubpd zmm4, zmm12, zmm16
    vsubpd zmm5, zmm13, zmm16
    vmulpd zmm18, zmm8, zmm4
    vmulpd zmm19, zmm8, zmm5
    vfnmadd231pd zmm18, zmm9, zmm2
    vfnmadd231pd zmm19, zmm9, zmm3
    vcmppd k1, zmm7, zmm29, 14
    vcmppd k2, zmm19, zmm29, 14
    vsubpd zmm7, zmm6, zmm7
    vsubpd zmm19, zmm18, zmm19
    vdivpd zmm6, zmm6, zmm7
    vdivpd zmm18, zmm18, zmm19
    vfmadd213pd zmm0, zmm18, zmm10
    vfmadd213pd zmm1, zmm18, zmm12
    vcvtpd2dq ymm0, zmm0
    vcvtpd2dq ymm1, zmm1
    vmovdqu [T + NODE_X + rsi * 4], ymm0
    vmovdqu [T + NODE_Y + rsi * 4], ymm1
    vpxor xmm2, xmm2, xmm2
    vmovdqu [T + NODE_OUT + rsi * 4], ymm2
    vmovapd zmm3, zmm28
    vmovapd zmm4, zmm27
    vpermi2pd zmm3, zmm18, zmm6
    vpermi2pd zmm4, zmm18, zmm6
    lea eax, [rsi * 2]
    vmovupd [T + EV_T + rax * 8], zmm3
    vmovupd [T + EV_T + rax * 8 + 64], zmm4
    kmovb ecx, k2
    kmovb edx, k1
    pdep ecx, ecx, r10d
    pdep edx, edx, ebp
    or ecx, edx
    kmovw k1, ecx
    vpblendmd zmm5{k1}, zmm26, zmm30
    vmovdqu32 [T + EV_SIGN + rax * 4], zmm5
    add esi, 8
%endmacro
%endif

bucket_blocks:
    vpbroadcastd W0, [int_max]
    vpbroadcastd W1, [int_min]
    xor ecx, ecx
.range:
    vpminsd W0, W0, [rbx + rcx * 4 + B_X0]
    vpmaxsd W1, W1, [rbx + rcx * 4 + B_X1]
    add ecx, WIDE / 4
    cmp ecx, r10d
    jb .range
%ifdef AVX2
    REDUCE_D mm0, mm2, vpminsd
    REDUCE_D mm1, mm2, vpmaxsd
%else
    HMINSD mm0, mm2
    HMAXSD mm1, mm2
%endif
    vmovd r11d, xmm0
    vmovd eax, xmm1
    sub eax, r11d
    cmp eax, WILD_SPREAD
    jae wild_crossings
    or eax, 1
    bsr ecx, eax
    xor eax, eax
    sub ecx, 7
    cmovs ecx, eax
    mov [T + TC.sweep_low], r11d
    mov [T + TC.sweep_shift], ecx
    lea rdi, [T + SWEEP_ENDS]
    mov esi, 17
    ZERO64
.clear:
    CLEAR64 rdi
    add rdi, 64
    dec esi
    jnz .clear
    lea rdi, [T + SWEEP_ENDS]
.tally:
    cmp dword [rbx + rsi * 4 + B_MASK], 0
    je .tally_next
    mov eax, [rbx + rsi * 4 + B_X0]
    sub eax, r11d
    shrx eax, eax, ecx
    inc dword [rdi + rax * 4 + 4]
.tally_next:
    inc esi
    cmp esi, r10d
    jb .tally
    xor eax, eax
    xor edx, edx
.prefix:
    add eax, [rdi + rdx * 4]
    mov [rdi + rdx * 4], eax
    inc edx
    cmp edx, 256
    jb .prefix
    lea rbp, [T + SB_BLOCKS]
    xor esi, esi
    xor edx, edx
.place:
    cmp dword [rbx + rsi * 4 + B_MASK], 0
    je .place_next
    mov eax, [rbx + rsi * 4 + B_X0]
    mov r12d, eax
    sub eax, r11d
    shrx eax, eax, ecx
    mov edx, [rdi + rax * 4]
    inc dword [rdi + rax * 4]
    mov [T + SB_ORIG + rdx * 4], esi
    mov [rbp + rdx * 4 + B_X0], r12d
    mov r12d, [rbx + rsi * 4 + B_X1]
    mov [rbp + rdx * 4 + B_X1], r12d
    mov r12d, [rbx + rsi * 4 + B_Y0]
    mov [rbp + rdx * 4 + B_Y0], r12d
    mov r12d, [rbx + rsi * 4 + B_Y1]
    mov [rbp + rdx * 4 + B_Y1], r12d
.place_next:
    inc esi
    cmp esi, r10d
    jb .place
    mov r10d, [rdi + 255 * 4]
    vpbroadcastd W0, [int_max]
    vpbroadcastd W1, [int_min]
%assign spare_at 0
%rep 64 / WIDE
    WMOVU [rbp + r10 * 4 + B_X0 + spare_at], W0
    WMOVU [rbp + r10 * 4 + B_X1 + spare_at], W1
%assign spare_at spare_at + WIDE
%endrep
    mov rdi, rbp
    xor r12d, r12d
    ret

%define RADIX_COUNTS (SCRATCH + 1024)
sort_raw_blocks:
    cmp r10d, 48
    jbe .small
    push rbp
    push r12
    push r13
    push r14
    lea rdi, [T + SB_KEY]
    mov r12d, 0x7FFFFFFF
    xor ecx, ecx
.lowest:
    mov eax, [rbx + rcx * 4 + B_X0]
    cmp eax, r12d
    cmovl r12d, eax
    inc ecx
    cmp ecx, r10d
    jb .lowest
    lea r8, [T + RADIX_COUNTS]
    mov rsi, r8
    mov ecx, 96
    ZERO64
.zero:
    CLEAR64 rsi
    add rsi, 64
    dec ecx
    jnz .zero
    xor edx, edx
.collect:
    cmp dword [rbx + rcx * 4 + B_MASK], 0
    je .collect_next
    mov eax, [rbx + rcx * 4 + B_X0]
    sub eax, r12d
    mov r9d, eax
    and r9d, 511
    inc dword [r8 + r9 * 4]
    mov r9d, eax
    shr r9d, 9
    and r9d, 511
    inc dword [r8 + r9 * 4 + 2048]
    mov r9d, eax
    shr r9d, 18
    inc dword [r8 + r9 * 4 + 4096]
    shl rax, 32
    or rax, rcx
    mov [rdi + rdx * 8], rax
    inc edx
.collect_next:
    inc ecx
    cmp ecx, r10d
    jb .collect
    cmp edx, 2
    jb .no_sort
    mov ebp, edx
    lea r9, [T + SB_SWAP]
    mov r13d, 32
.pass:
    mov rax, [rdi]
    shrx rax, rax, r13
    and eax, 511
    cmp [r8 + rax * 4], ebp
    je .pass_next
    xor eax, eax
    xor ecx, ecx
.prefix:
    mov edx, [r8 + rcx * 4]
    mov [r8 + rcx * 4], eax
    add eax, edx
    inc ecx
    cmp ecx, 512
    jb .prefix
    xor ecx, ecx
.move:
    mov rax, [rdi + rcx * 8]
    shrx rdx, rax, r13
    and edx, 511
    mov esi, [r8 + rdx * 4]
    mov [r9 + rsi * 8], rax
    inc esi
    mov [r8 + rdx * 4], esi
    inc ecx
    cmp ecx, ebp
    jb .move
    xchg rdi, r9
.pass_next:
    add r8, 2048
    add r13d, 9
    cmp r13d, 59
    jb .pass
    mov r8, rdi
.scatter:
    xor ecx, ecx
.sc_loop:
    mov eax, [r8 + rcx * 8]
    mov [T + SB_ORIG + rcx * 4], eax
    mov edx, [rbx + rax * 4 + B_X0]
    mov [T + SB_BLOCKS + B_X0 + rcx * 4], edx
    mov edx, [rbx + rax * 4 + B_Y0]
    mov [T + SB_BLOCKS + B_Y0 + rcx * 4], edx
    mov edx, [rbx + rax * 4 + B_X1]
    mov [T + SB_BLOCKS + B_X1 + rcx * 4], edx
    mov edx, [rbx + rax * 4 + B_Y1]
    mov [T + SB_BLOCKS + B_Y1 + rcx * 4], edx
    inc ecx
    cmp ecx, ebp
    jb .sc_loop
    mov eax, 0x7FFFFFFF
    mov edx, 0x80000000
    mov esi, 16
.spad:
    mov [T + SB_BLOCKS + B_X0 + rcx * 4], eax
    mov [T + SB_BLOCKS + B_Y0 + rcx * 4], eax
    mov [T + SB_BLOCKS + B_X1 + rcx * 4], edx
    mov [T + SB_BLOCKS + B_Y1 + rcx * 4], edx
    inc ecx
    dec esi
    jnz .spad
    mov eax, ebp
    pop r14
    pop r13
    pop r12
    pop rbp
    ret
.no_sort:
    pop r14
    pop r13
    pop r12
    pop rbp
.small:
    xor eax, eax
    ret

%macro APART 2
    mov eax, [%1 + B_X0]
    cmp eax, [%2 + B_X1]
    jg %%apart
    mov eax, [%2 + B_X0]
    cmp eax, [%1 + B_X1]
    jg %%apart
    mov eax, [%1 + B_Y0]
    cmp eax, [%2 + B_Y1]
    jg %%apart
    mov eax, [%2 + B_Y0]
    cmp eax, [%1 + B_Y1]
%%apart:
%endmacro

wild_crossings:
    pop rax
    call sort_raw_blocks
    test eax, eax
    jnz .sorted
    mov r10d, [T + TC.nblocks]
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    jmp find_crossings.few
.sorted:
    mov dword [T + TC.wild], 1
    mov [T + TC.sweep_low], eax
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    xor r14d, r14d
    xor ebp, ebp
.outer:
    mov r12d, [T + SB_ORIG + rbp * 4]
    call wild_turns
    mov r11d, ebp
    test eax, eax
    jnz .others
    inc r11d
    cmp r11d, [T + TC.sweep_low]
    jae .outer_next
.others:
    mov eax, [T + SB_BLOCKS + B_X0 + r11 * 4]
    cmp eax, [T + SB_BLOCKS + B_X1 + rbp * 4]
    jg .outer_next
    xor ecx, ecx
.lane:
    lea edx, [r11 + rcx]
    APART T + SB_BLOCKS + rdx * 4, T + SB_BLOCKS + rbp * 4
    jg .lane_next
    mov r13d, [T + SB_ORIG + rdx * 4]
    push rbp
    push r11
    push r12
    push rcx
    call wild_pair
    pop rcx
    pop r12
    pop r11
    pop rbp
.lane_next:
    inc ecx
    cmp ecx, WIDE / 4
    jb .lane
    add r11d, WIDE / 4
    cmp r11d, [T + TC.sweep_low]
    jb .others
.outer_next:
    inc ebp
    cmp ebp, [T + TC.sweep_low]
    jb .outer
    call finish_meets
    jmp place_meets

%macro WILD_BOX 2
    mov eax, [r8 + %1 * 4]
    mov edx, [r8 + %1 * 4 + 4]
    cmp eax, edx
    mov ecx, eax
    cmovg eax, edx
    cmovg edx, ecx
    mov [T + WILD_BOXES + %2 + B_X0], eax
    mov [T + WILD_BOXES + %2 + B_X1], edx
    mov eax, [r9 + %1 * 4]
    mov edx, [r9 + %1 * 4 + 4]
    cmp eax, edx
    mov ecx, eax
    cmovg eax, edx
    cmovg edx, ecx
    mov [T + WILD_BOXES + %2 + B_Y0], eax
    mov [T + WILD_BOXES + %2 + B_Y1], edx
%endmacro

wild_boxes:
    shl edx, 4
    mov esi, edx
    xor edi, edi
.lane:
    lea r11d, [rsi + rdi]
    WILD_BOX r11, r10
    add r10d, 4
    inc edi
    cmp edi, 16
    jb .lane
    ret

wild_turns:
    push rbp
    mov edx, r12d
    xor r10d, r10d
    call wild_boxes
    mov ebp, [rbx + r12 * 4 + B_MASK]
    popcnt ebp, ebp
    xor eax, eax
    cmp ebp, 2
    jbe .told
    mov esi, r12d
    shl esi, 4
    mov edx, 15
    xor ecx, ecx
.way:
    lea edi, [rsi + rcx]
    mov eax, [r8 + rdi * 4 + 4]
    sub eax, [r8 + rdi * 4]
    test eax, eax
    jg .rightward
    and edx, 14
.rightward:
    test eax, eax
    js .leftward
    and edx, 13
.leftward:
    mov eax, [r9 + rdi * 4 + 4]
    sub eax, [r9 + rdi * 4]
    test eax, eax
    jg .upward
    and edx, 11
.upward:
    test eax, eax
    js .downward
    and edx, 7
.downward:
    inc ecx
    cmp ecx, ebp
    jb .way
    xor eax, eax
    test edx, edx
    jnz .told
    xor ecx, ecx
    xor edi, edi
.first:
    lea edx, [rdi + 2]
.second:
    cmp edx, ebp
    jae .first_next
    APART T + WILD_BOXES + rdi * 4, T + WILD_BOXES + rdx * 4
    jg .second_next
    inc ecx
.second_next:
    inc edx
    jmp .second
.first_next:
    inc edi
    cmp edi, ebp
    jb .first
    lea edx, [rsi + rbp]
    mov eax, [r8 + rdx * 4]
    mov edi, [r9 + rdx * 4]
    sub eax, [r8 + rsi * 4]
    sub edi, [r9 + rsi * 4]
    or edi, eax
    xor eax, eax
    test edi, edi
    setz al
    xor eax, ecx
.told:
    pop rbp
    ret

wild_pair:
    mov edx, r12d
    xor r10d, r10d
    call wild_boxes
    mov edx, r13d
    mov r10d, 64
    call wild_boxes
    mov r11d, [rbx + r12 * 4 + B_MASK]
    shl r12d, 4
    xor ebp, ebp
.edge:
    bt r11d, ebp
    jnc .edge_next
    APART T + WILD_BOXES + rbp * 4, rbx + r13 * 4
    jg .edge_next
    lea esi, [r12 + rbp]
    mov ecx, r13d
    shl ecx, 4
    lea edx, [rsi + 1]
    sub edx, ecx
    mov edi, [rbx + r13 * 4 + B_MASK]
    cmp edx, 17
    ja .allowed
    mov eax, 0x7FFF
    je .limited
    mov eax, -2
    shlx eax, eax, edx
.limited:
    and edi, eax
.allowed:
    xor edx, edx
.lane:
    bt edi, edx
    jnc .lane_next
    APART T + WILD_BOXES + rbp * 4, T + WILD_BOXES + 64 + rdx * 4
    jg .lane_next
    lea eax, [rcx + rdx]
    mov [T + MEET_I + r14 * 4], esi
    mov [T + MEET_J + r14 * 4], eax
    inc r14d
.lane_next:
    inc edx
    cmp edx, 16
    jb .lane
    cmp r14d, HOLD
    jb .edge_next
    push rbp
    push r11
    push r12
    call test_meets
    pop r12
    pop r11
    pop rbp
.edge_next:
    inc ebp
    cmp ebp, 16
    jb .edge
    ret

find_crossings:
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    lea rbx, [T + RAW_BLOCKS]
    xor r12d, r12d
    xor r13d, r13d
    xor r14d, r14d
    mov dword [T + TC.nev], 1
    mov dword [T + TC.wild], 0
%ifndef AVX2
    vmovdqa32 zmm31, [iota]
    vpbroadcastd zmm30, [int_one]
    vpxord zmm29, zmm29, zmm29
%endif
    mov r10d, [T + TC.nblocks]
    cmp r10d, SORT_LEAST
    jbe .few
    call bucket_blocks
    push rdi
    push r10
    call find_loops
    pop r10
    pop rdi
    jmp .sweep
.few:
    call find_loops
    mov r10d, [T + TC.nblocks]
    mov rdi, rbx
    WMOVU W0, [iota]
    vpbroadcastd W1, [lane_step]
%assign spare_at 0
%rep (SORT_LEAST + 16) * 4 / WIDE
    WMOVU [T + SB_ORIG + spare_at], W0
    vpaddd W0, W0, W1
%assign spare_at spare_at + WIDE
%endrep
    mov dword [T + TC.sweep_low], 0
    mov dword [T + TC.sweep_shift], 31
    mov [T + SWEEP_ENDS], r10d
    mov [T + SWEEP_ENDS + 4], r10d
.sweep:
    xor ebp, ebp
    test r10d, r10d
    jz .swept
    mov ecx, [T + TC.sweep_shift]
%ifdef AVX2
    lea rsi, [pack8]
%endif
.outer:
    mov eax, [rdi + rbp * 4 + B_X1]
    sub eax, [T + TC.sweep_low]
    shrx eax, eax, ecx
    mov edx, [T + SWEEP_ENDS + rax * 4]
    lea r11d, [rbp + 1]
    cmp r11d, edx
    jae .outer_next
%ifdef AVX2
.again:
    vpbroadcastd ymm10, [rdi + rbp * 4 + B_X0]
    vpbroadcastd ymm11, [rdi + rbp * 4 + B_Y0]
    vpbroadcastd ymm12, [rdi + rbp * 4 + B_X1]
    vpbroadcastd ymm13, [rdi + rbp * 4 + B_Y1]
    vpbroadcastd ymm14, [T + SB_ORIG + rbp * 4]
.step:
    vmovdqu ymm0, [rdi + r11 * 4 + B_X0]
    vmovdqu ymm1, [rdi + r11 * 4 + B_Y0]
    vpcmpgtd ymm0, ymm0, ymm12
    vpcmpgtd ymm1, ymm1, ymm13
    vpcmpgtd ymm2, ymm10, [rdi + r11 * 4 + B_X1]
    vpcmpgtd ymm3, ymm11, [rdi + r11 * 4 + B_Y1]
    vpor ymm0, ymm0, ymm1
    vpor ymm2, ymm2, ymm3
    vpor ymm0, ymm0, ymm2
    vmovmskps eax, ymm0
    xor eax, 255
    vpmovzxbd ymm1, [rsi + rax * 8]
    vpermd ymm1, ymm1, [T + SB_ORIG + r11 * 4]
    vmovdqu [T + PAIR_I + r12 * 4], ymm14
    vmovdqu [T + PAIR_J + r12 * 4], ymm1
    popcnt eax, eax
    add r12d, eax
    add r11d, 8
    cmp r12d, HOLD
    jae .full
    cmp r11d, edx
    jb .step
%else
.again:
    vpbroadcastd zmm10, [rdi + rbp * 4 + B_X0]
    vpbroadcastd zmm11, [rdi + rbp * 4 + B_Y0]
    vpbroadcastd zmm12, [rdi + rbp * 4 + B_X1]
    vpbroadcastd zmm13, [rdi + rbp * 4 + B_Y1]
    vpbroadcastd zmm14, [T + SB_ORIG + rbp * 4]
.step:
    vpcmpd k1, zmm12, [rdi + r11 * 4 + B_X0], GE
    vpcmpd k1{k1}, zmm10, [rdi + r11 * 4 + B_X1], LE
    vpcmpd k1{k1}, zmm13, [rdi + r11 * 4 + B_Y0], GE
    vpcmpd k1{k1}, zmm11, [rdi + r11 * 4 + B_Y1], LE
    kmovw eax, k1
    vmovdqu32 zmm0, [T + SB_ORIG + r11 * 4]
    vpcompressd zmm0{k1}{z}, zmm0
    vmovdqu32 [T + PAIR_I + r12 * 4], zmm14
    vmovdqu32 [T + PAIR_J + r12 * 4], zmm0
    popcnt eax, eax
    add r12d, eax
    add r11d, 16
    cmp r12d, HOLD
    jae .full
    cmp r11d, edx
    jb .step
%endif
.outer_next:
    inc ebp
    cmp ebp, r10d
    jb .outer
.swept:
    call list_edges
    call list_lanes
    call finish_meets
    jmp place_meets
.full:
    push rbp
    push rdi
    push r10
    push r11
    push rdx
    call list_edges
    pop rdx
    pop r11
    pop r10
    pop rdi
    pop rbp
    mov ecx, [T + TC.sweep_shift]
%ifdef AVX2
    lea rsi, [pack8]
%endif
    cmp r11d, edx
    jb .again
    jmp .outer_next

test_meets:
    mov r11d, r14d
%ifdef AVX2
    mov ebp, 0xFF
    and r11d, -4
%else
    mov eax, 0xFF
    kmovw k7, eax
    and r11d, -8
%endif
    call meet_batches
    vmovdqu ymm0, [T + MEET_I + r11 * 4]
    vmovdqu ymm1, [T + MEET_J + r11 * 4]
    vmovdqu [T + MEET_I], ymm0
    vmovdqu [T + MEET_J], ymm1
    sub r14d, r11d
    ret

finish_meets:
    call test_meets
    test r14d, r14d
    jz .done
    mov eax, 0xFF
    bzhi eax, eax, r14d
%ifdef AVX2
    mov ebp, eax
    mov r11d, 4
%else
    kmovw k7, eax
    mov r11d, 8
%endif
    vpxor xmm0, xmm0, xmm0
    vmovdqu [T + MEET_I + r14 * 4], ymm0
    vmovdqu [T + MEET_J + r14 * 4], ymm0
    jmp meet_batches
.done:
    ret

%macro PUT_EVENT 1
    mov eax, [T + %1 + rbx * 4]
    mov ecx, [r10 + rax * 4]
    mov [r9 + rdx * 4], ecx
    mov [r10 + rax * 4], edx
    inc edx
%endmacro

place_meets:
    mov r11d, [T + TC.nev]
    mov esi, 1
    cmp esi, r11d
    jae .done
    vpxor xmm0, xmm0, xmm0
    vmovdqu [T + MEET_A + r11 * 4], ymm0
    vmovdqu [T + MEET_B + r11 * 4], ymm0
%ifndef AVX2
    vmovdqa64 zmm28, [meet_low]
    vmovdqa64 zmm27, [meet_high]
    vpternlogd zmm26, zmm26, zmm26, 0xFF
    mov r10d, 0x5555
    mov ebp, 0xAAAA
%endif
.batch:
    PLACE_BATCH
    cmp esi, r11d
    jb .batch

    lea r9, [T + EV_NEXT]
    lea r10, [T + HEAD]
    mov edx, 2
    mov ebx, 1
.event:
    PUT_EVENT MEET_A
    PUT_EVENT MEET_B
    inc ebx
    cmp ebx, r11d
    jb .event
.done:
    ret

%macro MEET_ORDER 2
    mov eax, [T + MEET_A + %1 * 4]
    mov ecx, [T + MEET_B + %1 * 4]
    mov edx, eax
    mov edi, ecx
    shr edx, 4
    shr edi, 4
    xor r8d, r8d
    xor r9d, r9d
    cmp dword [T + TC.nblocks], 48
    jbe %%plain
    mov r8d, [T + RAW_BLOCKS + rdx * 4 + B_X0]
    mov r9d, [T + RAW_BLOCKS + rdi * 4 + B_X0]
    cmp r8d, r9d
    jle %%plain
    xchg eax, ecx
    xchg edx, edi
    xchg r8d, r9d
%%plain:
    mov [T + SCRATCH + %2], r8d
    mov [T + SCRATCH + %2 + 4], edx
    mov [T + SCRATCH + %2 + 8], r9d
    mov [T + SCRATCH + %2 + 12], edi
    mov [T + SCRATCH + %2 + 16], eax
    mov [T + SCRATCH + %2 + 20], ecx
%endmacro

meets_before:
    cmp dword [T + TC.wild], 0
    je .ranks
    cmp edx, ecx
    ret
.ranks:
    push rax
    push rcx
    push rdx
    push rdi
    push r8
    push r9
    push r10
    push r11
    mov r10d, edx
    mov r11d, ecx
    shr r10d, 1
    shr r11d, 1
    MEET_ORDER r10, 0
    MEET_ORDER r11, 32
    xor ecx, ecx
.rank:
    mov eax, [T + SCRATCH + rcx * 4]
    cmp eax, [T + SCRATCH + rcx * 4 + 32]
    jne .ranked
    inc ecx
    cmp ecx, 6
    jb .rank
.ranked:
    setl al
    neg al
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rdx
    pop rcx
    pop rax
    ret
