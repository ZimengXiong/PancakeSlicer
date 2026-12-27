make_bands:
    lea r8, [T + RAW_BLOCKS]
    mov r11d, [T + TC.nblocks]
%ifdef AVX2
    vpbroadcastd ymm5, [int_max]
    vpbroadcastd ymm6, [int_min]
    vmovdqa ymm3, ymm5
    vmovdqa ymm4, ymm6
    vpxor xmm7, xmm7, xmm7
%else
    vpbroadcastd zmm5, [int_max]
    vpbroadcastd zmm6, [int_min]
    vmovdqa32 zmm3, zmm5
    vmovdqa32 zmm4, zmm6
%endif
    xor ecx, ecx
.bounds:
%ifdef AVX2
    vpcmpeqd ymm0, ymm7, [r8 + rcx * 4 + B_MASK]
    vpcmpeqd ymm2, ymm7, [r8 + rcx * 4 + B_MASK + 32]
    vmovdqu ymm8, [r8 + rcx * 4 + B_Y0]
    vmovdqu ymm9, [r8 + rcx * 4 + B_Y0 + 32]
    vpblendvb ymm8, ymm8, ymm5, ymm0
    vpblendvb ymm9, ymm9, ymm5, ymm2
    vpminsd ymm0, ymm8, ymm9
    vmovdqu ymm1, [r8 + rcx * 4 + B_Y1]
    vpmaxsd ymm1, ymm1, [r8 + rcx * 4 + B_Y1 + 32]
    vpminsd ymm3, ymm3, ymm0
    vpmaxsd ymm4, ymm4, ymm1
%else
    vmovdqu32 zmm2, [r8 + rcx * 4 + B_MASK]
    vptestmd k1, zmm2, zmm2
    vmovdqa32 zmm0, zmm5
    vmovdqu32 zmm0{k1}, [r8 + rcx * 4 + B_Y0]
    vmovdqu32 zmm1, [r8 + rcx * 4 + B_Y1]
    vpminsd zmm3, zmm3, zmm0
    vpmaxsd zmm4, zmm4, zmm1
%endif
    add ecx, 16
    cmp ecx, r11d
    jb .bounds
%ifdef AVX2
    REDUCE_D mm3, mm2, vpminsd
    REDUCE_D mm4, mm2, vpmaxsd
%else
    HMINSD mm3, mm2
    HMAXSD mm4, mm2
%endif
    vmovd eax, xmm3
    vmovd ecx, xmm4
    mov [T + TC.band_low], eax
    mov [T + TC.band_high], ecx
    sub ecx, eax
    or ecx, 1
    bsr ecx, ecx
    xor r8d, r8d
    sub ecx, BAND_BITS
    cmovs ecx, r8d
    mov [T + TC.band_shift], ecx
.sized:
    lea rdi, [T + BAND_FIRST]
    mov esi, 5
    ZERO64
.clear:
    CLEAR64 rdi
    add rdi, 64
    dec esi
    jnz .clear
    lea r8, [T + RAW_BLOCKS]
    lea r9, [T + BAND_FIRST]
    mov r10d, [T + TC.band_low]
    mov ecx, [T + TC.band_shift]
    xor esi, esi
.tally:
    cmp dword [r8 + rsi * 4 + B_MASK], 0
    je .tally_next
    mov eax, [r8 + rsi * 4 + B_Y0]
    mov edx, [r8 + rsi * 4 + B_Y1]
    sub eax, r10d
    sub edx, r10d
    shr eax, cl
    shr edx, cl
    inc dword [r9 + rax * 4 + 4]
    dec dword [r9 + rdx * 4 + 8]
.tally_next:
    inc esi
    cmp esi, r11d
    jb .tally
    xor eax, eax
    xor edx, edx
    xor ebp, ebp
.prefix:
    add ebp, [r9 + rdx * 4]
    add eax, ebp
    mov [r9 + rdx * 4], eax
    inc edx
    cmp edx, 65
    jb .prefix
    cmp eax, BLOCKS - 64
    jb .fits
    mov dword [T + TC.band_shift], 31
    jmp .sized
.fits:
    lea rdi, [T + BAND_LIST]
    xor esi, esi
.place:
    cmp dword [r8 + rsi * 4 + B_MASK], 0
    je .place_next
    mov eax, [r8 + rsi * 4 + B_Y0]
    mov edx, [r8 + rsi * 4 + B_Y1]
    mov r12d, [r8 + rsi * 4 + B_X0]
    mov r13d, [r8 + rsi * 4 + B_X1]
    vmovd xmm0, eax
    vmovd xmm1, edx
    vmovd xmm2, [r8 + rsi * 4 + B_YS]
    vmovd xmm3, [r8 + rsi * 4 + B_YE]
    sub eax, r10d
    sub edx, r10d
    shr eax, cl
    shr edx, cl
.place_band:
    mov ebp, [r9 + rax * 4]
    mov [rdi + rbp * 4 + B_X0], r12d
    mov [rdi + rbp * 4 + B_X1], r13d
    vmovd [rdi + rbp * 4 + B_Y0], xmm0
    vmovd [rdi + rbp * 4 + B_Y1], xmm1
    vmovd [rdi + rbp * 4 + B_YS], xmm2
    vmovd [rdi + rbp * 4 + B_YE], xmm3
    mov [rdi + rbp * 4 + B_MASK], esi
    inc ebp
    mov [r9 + rax * 4], ebp
    inc eax
    cmp eax, edx
    jbe .place_band
.place_next:
    inc esi
    cmp esi, r11d
    jb .place
    ret

%macro BAND_BEGIN 0
    mov ecx, r14d
    sar ecx, 1
    cmp ecx, [T + TC.band_low]
    jl .scanned
    cmp ecx, [T + TC.band_high]
    jg .scanned
    sub ecx, [T + TC.band_low]
    mov ebx, ecx
    mov ecx, [T + TC.band_shift]
    shr ebx, cl
    xor ecx, ecx
    test ebx, ebx
    jz .band_first
    mov ecx, [T + BAND_FIRST + rbx * 4 - 4]
.band_first:
    mov ebx, [T + BAND_FIRST + rbx * 4]
    cmp ecx, ebx
    jae .scanned
    lea r10, [T + BAND_LIST]
%endmacro

%ifdef AVX2
%include "src-avx2/winding.inc"
%else
winding:
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    lea r10, [T + RAW_BLOCKS]
    mov ecx, r13d
    sar ecx, 1
    vpbroadcastd zmm16, ecx
    mov ecx, r14d
    sar ecx, 1
    vpbroadcastd zmm17, ecx
    push rbx
    push rbp
    xor edx, edx
    cmp dword [T + TC.banded], 0
    je .grouped
    BAND_BEGIN
    jmp .scan
.grouped:
    xor ebx, ebx
.groups:
    vpcmpd k1, zmm17, [T + RAW_GROUPS + rbx * 4 + B_Y0], GE
    vpcmpd k1{k1}, zmm17, [T + RAW_GROUPS + rbx * 4 + B_Y1], LT
    vpcmpd k1{k1}, zmm16, [T + RAW_GROUPS + rbx * 4 + B_X1], LE
    kmovw ebp, k1
    test ebp, ebp
    jz .groups_next
.group:
    tzcnt ecx, ebp
    blsr ebp, ebp
    add ecx, ebx
    shl ecx, 4
    mov [T + SCRATCH + 600], ebx
    lea ebx, [rcx + 16]
.scan:
    mov esi, ebx
    sub esi, ecx
    mov edi, 16
    cmp esi, edi
    cmova esi, edi
    mov edi, 0xFFFF
    bzhi edi, edi, esi
    kmovw k1, edi
    vpcmpd k1{k1}, zmm17, [r10 + rcx * 4 + B_Y0], GE
    vpcmpd k1{k1}, zmm17, [r10 + rcx * 4 + B_Y1], LT
    vpcmpd k1{k1}, zmm16, [r10 + rcx * 4 + B_X1], LE
    kortestw k1, k1
    jz .scan_next
    vpcmpd k2{k1}, zmm16, [r10 + rcx * 4 + B_X0], LT
    kandnw k3, k2, k1
    vpcmpd k4{k2}, zmm17, [r10 + rcx * 4 + B_YS], GE
    vpcmpd k4{k4}, zmm17, [r10 + rcx * 4 + B_YE], LT
    vpcmpd k5{k2}, zmm17, [r10 + rcx * 4 + B_YE], GE
    vpcmpd k5{k5}, zmm17, [r10 + rcx * 4 + B_YS], LT
    kmovw edi, k4
    popcnt edi, edi
    add edx, edi
    kmovw edi, k5
    popcnt edi, edi
    sub edx, edi
    kmovw esi, k3
    test esi, esi
    jz .scan_next
.straddle:
    tzcnt edi, esi
    blsr esi, esi
    add edi, ecx
    mov r11d, [r10 + rdi * 4 + B_MASK]
    cmp dword [T + TC.banded], 0
    cmovne edi, r11d
    kmovw k6, [T + RAW_BLOCKS + rdi * 4 + B_MASK]
    shl edi, 4
    vmovdqu32 zmm0, [r8 + rdi * 4]
    vmovdqu32 zmm1, [r8 + rdi * 4 + 4]
    vmovdqu32 zmm2, [r9 + rdi * 4]
    vmovdqu32 zmm3, [r9 + rdi * 4 + 4]
    vpcmpd k4{k6}, zmm17, zmm2, GE
    vpcmpd k4{k4}, zmm17, zmm3, LT
    vpcmpd k5{k6}, zmm17, zmm3, GE
    vpcmpd k5{k5}, zmm17, zmm2, LT
    kortestw k4, k5
    jz .straddle_next
    vpsubd zmm1, zmm1, zmm0
    vpsubd zmm3, zmm3, zmm2
    vpaddd zmm0, zmm0, zmm0
    vpaddd zmm2, zmm2, zmm2
    vpbroadcastd zmm4, r13d
    vpbroadcastd zmm5, r14d
    vpsubd zmm4, zmm4, zmm0
    vpsubd zmm5, zmm5, zmm2
    vcvtdq2pd zmm6, ymm1
    vcvtdq2pd zmm7, ymm3
    vcvtdq2pd zmm8, ymm4
    vcvtdq2pd zmm9, ymm5
    vmulpd zmm6, zmm6, zmm9
    vfnmadd231pd zmm6, zmm7, zmm8
    vextracti64x4 ymm1, zmm1, 1
    vextracti64x4 ymm3, zmm3, 1
    vextracti64x4 ymm4, zmm4, 1
    vextracti64x4 ymm5, zmm5, 1
    vcvtdq2pd zmm7, ymm1
    vcvtdq2pd zmm8, ymm3
    vcvtdq2pd zmm9, ymm4
    vcvtdq2pd zmm10, ymm5
    vmulpd zmm7, zmm7, zmm10
    vfnmadd231pd zmm7, zmm8, zmm9
    vpxorq zmm8, zmm8, zmm8
    vcmppd k1, zmm6, zmm8, 14
    vcmppd k2, zmm7, zmm8, 14
    kunpckbw k1, k2, k1
    vcmppd k2, zmm6, zmm8, 1
    vcmppd k3, zmm7, zmm8, 1
    kunpckbw k2, k3, k2
    kandw k4, k4, k1
    kandw k5, k5, k2
    mov r11d, eax
    sub r11d, edi
    cmp r11d, 16
    jae .count
    mov edi, 1
    shlx edi, edi, r11d
    kmovw k1, edi
    kandnw k4, k1, k4
    kandnw k5, k1, k5
.count:
    kmovw edi, k4
    popcnt edi, edi
    add edx, edi
    kmovw edi, k5
    popcnt edi, edi
    sub edx, edi
.straddle_next:
    test esi, esi
    jnz .straddle
.scan_next:
    add ecx, 16
    cmp ecx, ebx
    jb .scan
    cmp dword [T + TC.banded], 0
    jne .scanned
    mov ebx, [T + SCRATCH + 600]
    test ebp, ebp
    jnz .group
.groups_next:
    add ebx, 16
    cmp ebx, [T + TC.raw_groups]
    jb .groups
.scanned:
    pop rbp
    pop rbx
%endif
    mov ecx, [r9 + rax * 4 + 4]
    cmp ecx, [r9 + rax * 4]
    jg .left
    jl .right
    mov ecx, [r8 + rax * 4 + 4]
    cmp ecx, [r8 + rax * 4]
    jge .right
.left:
    inc edx
.right:
    mov eax, edx
    ret

order_events:
    push rax
    push rcx
    push rdx
    push r8
    push r9
    push r12
    push r13
    push r14
    mov r12d, ebp
    lea r8, [T + EV_T]
    mov rdi, r10
    mov rbx, r11
.group:
    mov r14d, ebp
    inc ebp
.insert:
    mov edx, ebp
    vmovsd xmm0, [r8 + rsi * 8]
.walk:
    mov eax, [rdi + rdx * 4 - 4]
    vucomisd xmm0, [r8 + rax * 8]
    ja .put
    mov [rdi + rdx * 4], eax
    dec edx
    cmp edx, r14d
    ja .walk
.put:
    mov [rdi + rdx * 4], esi
    mov esi, [r9 + rsi * 4]
    test esi, esi
    jz .loaded
    inc ebp
    mov eax, ebp
    sub eax, r14d
    cmp eax, 8
    jb .insert
    mov [rdi + rbp * 4], esi
    mov esi, [r9 + rsi * 4]
    test esi, esi
    jnz .group
    inc ebp
    jmp .size
.loaded:
    inc ebp
.size:
    mov r13d, 8
    mov eax, ebp
    sub eax, r12d
    cmp eax, r13d
    jbe .fill
.pass:
    mov edx, r12d
.part:
    mov esi, edx
    lea ecx, [rdx + r13]
    lea r14d, [rcx + r13]
    cmp r14d, ebp
    cmova r14d, ebp
    mov r9d, ecx
    cmp ecx, ebp
    jae .copy
.merge:
    mov eax, [rdi + rsi * 4]
    vmovsd xmm0, [r8 + rax * 8]
    mov r10d, [rdi + rcx * 4]
    vucomisd xmm0, [r8 + r10 * 8]
    jb .left
    mov [rbx + rdx * 4], r10d
    inc edx
    inc ecx
    cmp ecx, r14d
    jb .merge
    jmp .copy
.left:
    mov [rbx + rdx * 4], eax
    inc edx
    inc esi
    cmp esi, r9d
    jb .merge
    mov esi, ecx
.copy:
    mov eax, [rdi + rsi * 4]
    mov [rbx + rdx * 4], eax
    inc edx
    inc esi
    cmp edx, r14d
    jb .copy
    cmp edx, ebp
    jb .part
    xchg rdi, rbx
    add r13d, r13d
    lea eax, [r12 + r13]
    cmp eax, ebp
    jb .pass
    lea r10, [T + SEQ_EV]
    cmp rdi, r10
    je .fill
    lea rsi, [rdi + r12 * 4]
    lea rdi, [r10 + r12 * 4]
    mov ecx, ebp
    sub ecx, r12d
    rep movsd
.fill:
    lea rdi, [r11 + r12 * 4]
    mov ecx, ebp
    sub ecx, r12d
    pop r14
    pop r13
    pop r12
    pop r9
    pop r8
    pop rax
    rep stosd
    mov edx, eax
    pop rcx
    pop rax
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

%macro CLOSED_PAIRS 0
    popcnt edx, edx
    lea eax, [rsi + rdx]
    mov edi, [r8 + rax * 4]
    mov eax, [r9 + rax * 4]
    sub edi, [r8 + rsi * 4]
    sub eax, [r9 + rsi * 4]
    or edi, eax
    xor eax, eax
    test edi, edi
    jnz %%open
    inc eax
    xor edi, edi
    cmp edx, 9
    sete dil
    add eax, edi
%%open:
    cmp ecx, eax
%endmacro

%ifdef AVX2
%include "src-avx2/crossings.inc"
%else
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
    vpbroadcastd zmm20, [T + SB_BLOCKS + B_X0 + rbp * 4]
    vpbroadcastd zmm21, [T + SB_BLOCKS + B_Y0 + rbp * 4]
    vpbroadcastd zmm22, [T + SB_BLOCKS + B_X1 + rbp * 4]
    vpbroadcastd zmm23, [T + SB_BLOCKS + B_Y1 + rbp * 4]
    mov esi, eax
    shl esi, 4
    vmovdqu32 zmm0, [r8 + rsi * 4]
    vmovdqu32 zmm1, [r8 + rsi * 4 + 4]
    vmovdqu32 zmm2, [r9 + rsi * 4]
    vmovdqu32 zmm3, [r9 + rsi * 4 + 4]
    vpminsd zmm24, zmm0, zmm1
    vpminsd zmm25, zmm2, zmm3
    vpmaxsd zmm26, zmm0, zmm1
    vpmaxsd zmm27, zmm2, zmm3
    mov r11d, ebp
    mov edx, [rbx + rax * 4 + B_MASK]
    cmp edx, 3
    jbe .sp_mono
    kmovw k6, edx
    vpxord zmm4, zmm4, zmm4
    vpsubd zmm5, zmm1, zmm0
    vpsubd zmm6, zmm3, zmm2
    vpcmpd k2{k6}, zmm5, zmm4, GT
    kmovw ecx, k2
    cmp ecx, edx
    je .sp_mono
    vpcmpd k2{k6}, zmm5, zmm4, LT
    kmovw ecx, k2
    cmp ecx, edx
    je .sp_mono
    vpcmpd k2{k6}, zmm6, zmm4, GT
    kmovw ecx, k2
    cmp ecx, edx
    je .sp_mono
    vpcmpd k2{k6}, zmm6, zmm4, LT
    kmovw ecx, k2
    cmp ecx, edx
    je .sp_mono
    vpbroadcastd zmm4, [int_max]
    vmovdqa32 zmm4{k6}, zmm24
    xor ecx, ecx
%assign box_turn 1
%rep 8
    valignd zmm5, zmm4, zmm4, box_turn
    valignd zmm6, zmm26, zmm26, box_turn
    valignd zmm7, zmm25, zmm25, box_turn
    valignd zmm8, zmm27, zmm27, box_turn
    vpcmpd k2, zmm4, zmm6, LE
    vpcmpd k2{k2}, zmm5, zmm26, LE
    vpcmpd k2{k2}, zmm25, zmm8, LE
    vpcmpd k2{k2}, zmm7, zmm27, LE
    kmovw eax, k2
%if box_turn == 1
    and eax, 0x8000
%endif
    popcnt eax, eax
    add ecx, eax
%assign box_turn box_turn + 1
%endrep
    CLOSED_PAIRS
    je .sp_mono
    jmp .sp_others
.sp_mono:
    inc r11d
    cmp r11d, r10d
    jae .sp_outer_next
.sp_others:
    mov eax, [T + SB_BLOCKS + B_X0 + r11 * 4]
    cmp eax, [T + SCRATCH + 548]
    jg .sp_outer_next
    vpcmpd k1, zmm22, [T + SB_BLOCKS + B_X0 + r11 * 4], GE
    vpcmpd k1{k1}, zmm20, [T + SB_BLOCKS + B_X1 + r11 * 4], LE
    vpcmpd k1{k1}, zmm23, [T + SB_BLOCKS + B_Y0 + r11 * 4], GE
    vpcmpd k1{k1}, zmm21, [T + SB_BLOCKS + B_Y1 + r11 * 4], LE
    kmovw r12d, k1
    test r12d, r12d
    jz .sp_others_next
.sp_pair:
    tzcnt edi, r12d
    blsr r12d, r12d
    add edi, r11d
    mov edi, [T + SB_ORIG + rdi * 4]
    mov eax, [T + SCRATCH + 544]
    vpcmpd k2, zmm26, [rbx + rdi * 4 + B_X0]{1to16}, GE
    vpcmpd k2{k2}, zmm24, [rbx + rdi * 4 + B_X1]{1to16}, LE
    vpcmpd k2{k2}, zmm27, [rbx + rdi * 4 + B_Y0]{1to16}, GE
    vpcmpd k2{k2}, zmm25, [rbx + rdi * 4 + B_Y1]{1to16}, LE
    kmovw r13d, k2
    and r13d, [rbx + rax * 4 + B_MASK]
    jz .sp_pair_next
    kmovw k6, [rbx + rdi * 4 + B_MASK]
    mov r14d, edi
    shl r14d, 4
    vmovdqu32 zmm4, [r8 + r14 * 4]
    vmovdqu32 zmm5, [r8 + r14 * 4 + 4]
    vmovdqu32 zmm6, [r9 + r14 * 4]
    vmovdqu32 zmm7, [r9 + r14 * 4 + 4]
    vpminsd zmm8, zmm4, zmm5
    vpmaxsd zmm9, zmm4, zmm5
    vpminsd zmm10, zmm6, zmm7
    vpmaxsd zmm11, zmm6, zmm7
.sp_edge:
    tzcnt ecx, r13d
    blsr r13d, r13d
    lea eax, [rsi + rcx]
    vpbroadcastd zmm12, ecx
    vpermd zmm16, zmm12, zmm24
    vpermd zmm17, zmm12, zmm26
    vpermd zmm18, zmm12, zmm25
    vpermd zmm19, zmm12, zmm27
    vpcmpd k3{k6}, zmm17, zmm8, GE
    vpcmpd k3{k3}, zmm16, zmm9, LE
    vpcmpd k3{k3}, zmm19, zmm10, GE
    vpcmpd k3{k3}, zmm18, zmm11, LE
    kmovw edx, k3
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
    add r11d, 16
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
    mov eax, [rbx + rbp * 4 + B_MASK]
    test eax, eax
    jz .outer_next
    vpbroadcastd zmm20, [rbx + rbp * 4 + B_X0]
    vpbroadcastd zmm21, [rbx + rbp * 4 + B_Y0]
    vpbroadcastd zmm22, [rbx + rbp * 4 + B_X1]
    vpbroadcastd zmm23, [rbx + rbp * 4 + B_Y1]
    mov esi, ebp
    shl esi, 4
    vmovdqu32 zmm0, [r8 + rsi * 4]
    vmovdqu32 zmm1, [r8 + rsi * 4 + 4]
    vmovdqu32 zmm2, [r9 + rsi * 4]
    vmovdqu32 zmm3, [r9 + rsi * 4 + 4]
    vpminsd zmm24, zmm0, zmm1
    vpminsd zmm25, zmm2, zmm3
    vpmaxsd zmm26, zmm0, zmm1
    vpmaxsd zmm27, zmm2, zmm3
    mov edx, eax
    mov r11d, ebp
    cmp edx, 3
    jbe .monotone
    kmovw k6, edx
    vpcmpd k2{k6}, zmm1, zmm0, GT
    vpcmpd k3{k6}, zmm1, zmm0, LT
    vpcmpd k4{k6}, zmm3, zmm2, GT
    vpcmpd k5{k6}, zmm3, zmm2, LT
%assign m 2
%rep 4
    ktestw k%+m, k6
    jc .monotone
%assign m m+1
%endrep
    jmp .compare
.monotone:
    inc r11d
    cmp r11d, r10d
    jae .outer_next
.compare:
    mov ecx, r11d
    and r11d, -16
    and ecx, 15
    mov edx, 0xFFFF
    shl edx, cl
    kmovw k7, edx
.others:
    vpcmpd k1{k7}, zmm22, [rbx + r11 * 4 + B_X0], GE
    vpcmpd k1{k1}, zmm20, [rbx + r11 * 4 + B_X1], LE
    vpcmpd k1{k1}, zmm23, [rbx + r11 * 4 + B_Y0], GE
    vpcmpd k1{k1}, zmm21, [rbx + r11 * 4 + B_Y1], LE
    kxnorw k7, k7, k7
    kmovw r12d, k1
    test r12d, r12d
    jz .others_next
.pair:
    tzcnt edi, r12d
    blsr r12d, r12d
    add edi, r11d
    vpcmpd k2, zmm26, [rbx + rdi * 4 + B_X0]{1to16}, GE
    vpcmpd k2{k2}, zmm24, [rbx + rdi * 4 + B_X1]{1to16}, LE
    vpcmpd k2{k2}, zmm27, [rbx + rdi * 4 + B_Y0]{1to16}, GE
    vpcmpd k2{k2}, zmm25, [rbx + rdi * 4 + B_Y1]{1to16}, LE
    kmovw r13d, k2
    and r13d, [rbx + rbp * 4 + B_MASK]
    jz .pair_next
    kmovw k6, [rbx + rdi * 4 + B_MASK]
    mov r14d, edi
    shl r14d, 4
    vmovdqu32 zmm4, [r8 + r14 * 4]
    vmovdqu32 zmm5, [r8 + r14 * 4 + 4]
    vmovdqu32 zmm6, [r9 + r14 * 4]
    vmovdqu32 zmm7, [r9 + r14 * 4 + 4]
    vpminsd zmm8, zmm4, zmm5
    vpmaxsd zmm9, zmm4, zmm5
    vpminsd zmm10, zmm6, zmm7
    vpmaxsd zmm11, zmm6, zmm7
.edge:
    tzcnt ecx, r13d
    blsr r13d, r13d
    lea eax, [rsi + rcx]
    vpbroadcastd zmm12, ecx
    vpermd zmm16, zmm12, zmm24
    vpermd zmm17, zmm12, zmm26
    vpermd zmm18, zmm12, zmm25
    vpermd zmm19, zmm12, zmm27
    vpcmpd k3{k6}, zmm17, zmm8, GE
    vpcmpd k3{k3}, zmm16, zmm9, LE
    vpcmpd k3{k3}, zmm19, zmm10, GE
    vpcmpd k3{k3}, zmm18, zmm11, LE
    kmovw edx, k3
    lea ecx, [rax + 1]
    sub ecx, r14d
    js .tested
    mov edi, -2
    shl edi, cl
    and edx, edi
.tested:
    test edx, edx
    jz .enext
    call test_edges
.enext:
    test r13d, r13d
    jnz .edge
.pair_next:
    test r12d, r12d
    jnz .pair
.others_next:
    add r11d, 16
    cmp r11d, r10d
    jb .others
.outer_next:
    inc ebp
    cmp ebp, r10d
    jb .outer
    ret

%endif

test_edges:
    blsr edi, edx
    jnz .multi
    tzcnt ecx, edx
    add ecx, r14d
    jmp .pair
.multi:
    push rsi
    push rax
    mov esi, edx
.mloop:
    tzcnt ecx, esi
    blsr esi, esi
    add ecx, r14d
    mov eax, [rsp]
    call .pair
    test esi, esi
    jnz .mloop
    pop rax
    pop rsi
    ret
.pair:
    mov edi, eax
    cmp eax, ecx
    cmova eax, ecx
    cmova ecx, edi
    vmovq xmm0, [r8 + rax * 4]
    vmovq xmm1, [r9 + rax * 4]
    vmovhps xmm0, xmm0, [r8 + rcx * 4]
    vmovhps xmm1, xmm1, [r9 + rcx * 4]
    vcvtdq2pd ymm0, xmm0
    vcvtdq2pd ymm1, xmm1
    vmovddup ymm12, ymm0
    vmovddup ymm13, ymm1
    vunpckhpd ymm2, ymm0, ymm0
    vunpckhpd ymm3, ymm1, ymm1
    vperm2f128 ymm14, ymm0, ymm0, 1
    vperm2f128 ymm15, ymm1, ymm1, 1
    vsubpd ymm2, ymm2, ymm12
    vsubpd ymm3, ymm3, ymm13
    vsubpd ymm14, ymm14, ymm12
    vsubpd ymm15, ymm15, ymm13
    vmulpd ymm15, ymm2, ymm15
    vfnmadd231pd ymm15, ymm3, ymm14
    vxorpd xmm0, xmm0, xmm0
    vcmppd ymm0, ymm15, ymm0, 14
    vmovmskpd edx, ymm0
    mov edi, 0x0660
    bt edi, edx
    jc .hit
    vpsllq ymm0, ymm15, 1
    vptest ymm0, ymm0
    jnz .ret
.hit:
    mov edi, [r8 + rcx * 4 + 4]
    cmp edi, [r8 + rax * 4]
    jne .apart
    mov edi, [r9 + rcx * 4 + 4]
    cmp edi, [r9 + rax * 4]
    je .ret
.apart:
    test edx, edx
    jz .overlap
    vextractf128 xmm14, ymm15, 1
    vunpcklpd xmm0, xmm14, xmm15
    vunpckhpd xmm1, xmm14, xmm15
    vsubpd xmm1, xmm0, xmm1
    vdivpd xmm0, xmm0, xmm1
    vunpcklpd xmm2, xmm2, xmm3
    vunpcklpd xmm12, xmm12, xmm13
    vmovddup xmm1, xmm0
    vfmadd213pd xmm1, xmm2, xmm12
    vcvtpd2dq xmm1, xmm1
    mov edi, [T + TC.nev]
    cmp edi, NODES - 2
    jae too_complex
    inc dword [T + TC.nev]
    vmovd [T + NODE_X + rdi * 4], xmm1
    vpextrd [T + NODE_Y + rdi * 4], xmm1, 1
    mov dword [T + NODE_OUT + rdi * 4], 0
    add edi, edi
    vmovupd [T + EV_T + rdi * 8], xmm0
    vmovd xmm1, edx
    and edx, 2
    dec edx
    mov [T + EV_SIGN + rdi * 4 + 4], edx
    mov edx, [T + HEAD + rax * 4]
    mov [T + HEAD + rax * 4], edi
    mov [T + EV_NEXT + rdi * 4], edx
    vmovd eax, xmm1
    shr eax, 2
    and eax, 2
    dec eax
    mov [T + EV_SIGN + rdi * 4], eax
    mov edx, [T + HEAD + rcx * 4]
    lea eax, [rdi + 1]
    mov [T + HEAD + rcx * 4], eax
    mov [T + EV_NEXT + rdi * 4 + 4], edx
.ret:
    ret
.overlap:
    mov dword [T + TC.errors], 1
    ret

loop_turns:
    push rbx
    push rbp
    lea r8, [T + RAW_SRC]
    lea r10, [T + UX]
    lea r11, [T + UY]
    mov eax, edx
    lea ecx, [r9 + 1]
    mov ebx, [r8 + rax * 4]
    vxorps xmm0, xmm0, xmm0
    vmovapd xmm1, xmm0
    vmovapd xmm2, xmm0
    vmovapd xmm9, [abs_mask]
.edge:
    mov ebp, [r8 + rax * 4]
    cmp ebp, ebx
    je .next
    vmovsd xmm3, [r10 + rbx * 8]
    vmovsd xmm4, [r11 + rbx * 8]
    vmovsd xmm5, [r10 + rbp * 8]
    vmovsd xmm6, [r11 + rbp * 8]
    vmulsd xmm7, xmm3, xmm6
    vfnmadd231sd xmm7, xmm4, xmm5
    vmulsd xmm8, xmm3, xmm5
    vfmadd231sd xmm8, xmm4, xmm6
    vandpd xmm3, xmm7, xmm9
    vandpd xmm4, xmm8, xmm9
    vaddsd xmm3, xmm3, xmm4
    vdivsd xmm4, xmm7, xmm3
    vxorpd xmm5, xmm5, xmm5
    vucomisd xmm8, xmm5
    jae .turned
    vandnpd xmm6, xmm9, xmm4
    vorpd xmm6, xmm6, [two_lo]
    vsubsd xmm4, xmm6, xmm4
.turned:
    vaddsd xmm0, xmm0, xmm4
    vminsd xmm1, xmm1, xmm0
    vmaxsd xmm2, xmm2, xmm0
    mov ebx, ebp
.next:
    inc eax
    cmp eax, r14d
    cmove eax, r13d
    dec ecx
    jnz .edge
    vsubsd xmm2, xmm2, xmm1
    vmovsd xmm3, [turn_limit]
    vucomisd xmm2, xmm3
    pop rbp
    pop rbx
    ret

mark_range:
    test ecx, ecx
    jz .done
    inc dword [T + TC.dropped]
    cmp dword [T + TC.track], 0
    je .done
    push rbx
    vxorps xmm5, xmm5, xmm5
    vmovss xmm4, [far_away]
    lea r8, [T + RAW_SRC]
    lea r9, [T + FLAG]
    lea r10, [T + DROP_LO]
    lea r11, [T + DROP_HI]
    vxorps xmm2, xmm2, xmm2
    vxorpd xmm3, xmm3, xmm3
    vucomisd xmm0, xmm3
    je .edge
    call .project
    vmovaps xmm2, xmm0
.edge:
    mov edx, [r8 + rax * 4]
    lea ebx, [rax + 1]
    cmp ebx, r14d
    cmove ebx, r13d
    cmp edx, [r8 + rbx * 4]
    je .next
    vmovaps xmm3, xmm4
    cmp ecx, 1
    jne .spread
    vucomisd xmm1, [one]
    jae .spread
    vmovapd xmm0, xmm1
    call .project
    vmovaps xmm3, xmm0
.spread:
    cmp byte [r9 + rdx], 0
    jne .wider
    mov byte [r9 + rdx], 1
    vmovss [r10 + rdx * 4], xmm2
    vmovss [r11 + rdx * 4], xmm3
    jmp .next
.wider:
    vminss xmm2, xmm2, [r10 + rdx * 4]
    vmaxss xmm3, xmm3, [r11 + rdx * 4]
    vmovss [r10 + rdx * 4], xmm2
    vmovss [r11 + rdx * 4], xmm3
.next:
    vmovaps xmm2, xmm5
    mov eax, ebx
    dec ecx
    jnz .edge
    pop rbx
.done:
    ret
.project:
    push rsi
    push rdi
    lea rsi, [T + RAW_X]
    lea rdi, [T + RAW_Y]
    LOADPT xmm6, rsi, rdi, rax
    lea edx, [rax + 1]
    LOADPT xmm7, rsi, rdi, rdx
    vsubpd xmm7, xmm7, xmm6
    vmovddup xmm8, xmm0
    vfmadd231pd xmm6, xmm7, xmm8
    mov edx, [r8 + rax * 4]
    mov rsi, [T + TC.src]
    mov rdi, [rsi + SET.y]
    mov rsi, [rsi + SET.x]
    LOADPT xmm7, rsi, rdi, rdx
    vsubpd xmm6, xmm6, xmm7
    lea rsi, [T + UX]
    vmovsd xmm7, [rsi + rdx * 8]
    lea rsi, [T + UY]
    vmovhpd xmm7, xmm7, [rsi + rdx * 8]
    vmulpd xmm6, xmm6, xmm7
    vhaddpd xmm6, xmm6, xmm6
    vcvtsd2ss xmm0, xmm6, xmm6
    pop rdi
    pop rsi
    ret

copy_range:
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    mov rdx, [T + TC.dst]
    mov r10, [rdx + SET.x]
    mov r11, [rdx + SET.y]
    test ecx, ecx
    jz .done
.part:
    mov edx, r14d
    sub edx, eax
    cmp edx, ecx
    cmova edx, ecx
    sub ecx, edx
.chunk:
%ifdef AVX2
    vmovdqu ymm0, [r8 + rax * 4]
    vmovdqu ymm1, [r9 + rax * 4]
    vmovdqu [r10 + rdi * 4], ymm0
    vmovdqu [r11 + rdi * 4], ymm1
    mov esi, 8
%else
    vmovdqu32 zmm0, [r8 + rax * 4]
    vmovdqu32 zmm1, [r9 + rax * 4]
    vmovdqu32 [r10 + rdi * 4], zmm0
    vmovdqu32 [r11 + rdi * 4], zmm1
    mov esi, 16
%endif
    cmp edx, esi
    cmovb esi, edx
    add eax, esi
    add edi, esi
    sub edx, esi
    jnz .chunk
    mov eax, r13d
    test ecx, ecx
    jnz .part
.done:
    ret

resolve:
    mov dword [T + TC.dropped], 0
    cmp dword [T + TC.track], 0
    je .cleared
    mov rax, [T + TC.src]
    mov ecx, [rax + SET.ns]
    add ecx, 63
    shr ecx, 6
    lea rdi, [T + FLAG]
    ZERO64
.clear_flags:
    CLEAR64 rdi
    add rdi, 64
    dec ecx
    jnz .clear_flags
    call trim_insets
.cleared:
    lea rbx, [T + RAW_BLOCKS]
    lea rsi, [T + TC.setRaw]
    call make_blocks
    mov ecx, [T + TC.nblocks]
    xor eax, eax
    cmp ecx, BAND_LEAST
    seta al
    mov [T + TC.banded], eax
    jbe .few
    push rbx
    call make_bands
    pop rbx
    jmp .indexed
.few:
    lea rdi, [T + RAW_GROUPS]
    call make_groups
    mov [T + TC.raw_groups], eax
.indexed:
    mov ecx, [T + TC.setRaw + SET.ns]
    add ecx, 15
    shr ecx, 4
    lea rdi, [T + HEAD]
    ZERO64
.clear:
    CLEAR64 rdi
    add rdi, 64
    dec ecx
    jnz .clear
    mov dword [T + TC.errors], 0
    call find_crossings
    mov rax, [T + TC.dst]
    mov dword [rax + SET.nc], 0
    mov dword [rax + SET.ns], 16
    cmp dword [T + TC.normalizing], 1
    jbe .forward
    mov dword [T + TC.normalizing], 1
.forward:
    mov dword [T + TC.save + 36], 1
.restart:
    mov dword [T + TC.nchain], 1
    mov dword [T + TC.contour], 0
.contour:
    mov eax, [T + TC.contour]
    cmp eax, [T + TC.setRaw + SET.nc]
    jae .trace
    inc dword [T + TC.contour]
    lea r8, [T + RAW_CS]
    lea r9, [T + RAW_CN]
    mov r13d, [r8 + rax * 4]
    mov r14d, [r9 + rax * 4]
    add r14d, r13d
    mov [T + TC.lo], r13d
    mov [T + TC.hi], r14d

    lea r8, [T + HEAD]
    lea r9, [T + EV_NEXT]
    lea r10, [T + SEQ_EV]
    lea r11, [T + SEQ_EDGE]
    xor ebp, ebp
    mov ecx, r13d
.scan:
%ifdef AVX2
    vpxor xmm0, xmm0, xmm0
    vpcmpeqd ymm1, ymm0, [r8 + rcx * 4]
    vpcmpeqd ymm2, ymm0, [r8 + rcx * 4 + 32]
    vmovmskps eax, ymm1
    vmovmskps edx, ymm2
    shl edx, 8
    or eax, edx
    xor eax, 0xFFFF
%else
    vmovdqu32 zmm0, [r8 + rcx * 4]
    vptestmd k1, zmm0, zmm0
    kmovw eax, k1
%endif
    test eax, eax
    jz .scan_next
.scan_edge:
    tzcnt edx, eax
    blsr eax, eax
    add edx, ecx
    mov esi, [r8 + rdx * 4]
    mov [r10 + rbp * 4], esi
    mov [r11 + rbp * 4], edx
    inc ebp
    mov esi, [r9 + rsi * 4]
    test esi, esi
    jz .ordered_edge
    cmp dword [r9 + rsi * 4], 0
    jne .many
    mov edi, [r10 + rbp * 4 - 4]
    vmovsd xmm0, [T + EV_T + rsi * 8]
    vucomisd xmm0, [T + EV_T + rdi * 8]
    ja .second
    mov [r10 + rbp * 4 - 4], esi
    mov esi, edi
.second:
    mov [r10 + rbp * 4], esi
    mov [r11 + rbp * 4], edx
    inc ebp
    jmp .ordered_edge
.many:
    dec ebp
    call order_events
.ordered_edge:
    test eax, eax
    jnz .scan_edge
.scan_next:
    add ecx, 16
    cmp ecx, r14d
    jb .scan
    mov [T + TC.nseq], ebp
    test ebp, ebp
    jnz .cut
    cmp dword [T + TC.save + 36], 0
    je .contour

    call tallest_edge
    call middle_winding
    mov ebp, eax
    cmp eax, 1
    je .whole
    test eax, eax
    jnz .whole_drop
    cmp dword [T + TC.normalizing], 0
    je .whole_drop
    inc dword [T + TC.dropped]
.whole:
    cmp dword [T + TC.track], 0
    je .copy
    mov eax, r14d
    sub eax, r13d
    cmp eax, 8
    ja .copy
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    vpbroadcastd xmm0, [int_max]
    vpbroadcastd xmm1, [int_min]
    mov eax, r13d
.bounds:
    vmovd xmm2, [r8 + rax * 4]
    vpinsrd xmm2, xmm2, [r9 + rax * 4], 1
    vpminsd xmm0, xmm0, xmm2
    vpmaxsd xmm1, xmm1, xmm2
    inc eax
    cmp eax, r14d
    jb .bounds
    vpsubd xmm1, xmm1, xmm0
    vmovd eax, xmm1
    vpextrd edx, xmm1, 1
    cmp eax, 50
    jb .whole_drop
    cmp edx, 50
    jb .whole_drop
.copy:
    push rbp
    mov rax, [T + TC.dst]
    mov edi, [rax + SET.ns]
    mov eax, r13d
    mov ecx, r14d
    sub ecx, r13d
    push rdi
    call copy_range
    mov ecx, edi
    pop rax
    pop rbp
    mov rdi, [T + TC.dst]
    test ebp, ebp
    jnz .close
    call .reverse_contour
    jmp .close
.reverse_contour:
    mov r8, [rdi + SET.x]
    mov r9, [rdi + SET.y]
    mov edx, eax
    lea esi, [rcx - 1]
.reverse:
    mov ebp, [r8 + rdx * 4]
    mov r10d, [r8 + rsi * 4]
    mov [r8 + rdx * 4], r10d
    mov [r8 + rsi * 4], ebp
    mov ebp, [r9 + rdx * 4]
    mov r10d, [r9 + rsi * 4]
    mov [r9 + rdx * 4], r10d
    mov [r9 + rsi * 4], ebp
    inc edx
    dec esi
    cmp edx, esi
    jb .reverse
    ret
.close:
    sub ecx, eax
    call close_contour
    jmp .contour
.whole_drop:
    vxorpd xmm0, xmm0, xmm0
    vmovsd xmm1, [one]
    mov eax, r13d
    mov ecx, r14d
    sub ecx, r13d
    call mark_range
    jmp .contour

.cut:
    call start_winding
    mov ebx, eax
    mov r12d, ecx
    xor ebp, ebp
.chain:
    lea r10, [T + SEQ_EV]
    lea r11, [T + SEQ_EDGE]
    mov esi, [r10 + r12 * 4]
    lea r8, [T + EV_SIGN]
    add ebx, [r8 + rsi * 4]
    mov edx, [r11 + r12 * 4]
    lea ecx, [r12 + 1]
    xor eax, eax
    cmp ecx, [T + TC.nseq]
    cmove ecx, eax
    mov edi, [r10 + rcx * 4]
    mov r9d, [r11 + rcx * 4]
    sub r9d, edx
    test ecx, ecx
    jnz .ordered
    add r9d, r14d
    sub r9d, r13d
.ordered:
    mov r12d, ecx
    lea eax, [rdx + 1]
    cmp eax, r14d
    cmove eax, r13d
    cmp ebx, [T + TC.save + 36]
    jne .drop
    mov ecx, [T + TC.nchain]
    inc dword [T + TC.nchain]
    lea r8, [T + CH_START]
    mov [r8 + rcx * 4], eax
    lea r8, [T + CH_COUNT]
    mov [r8 + rcx * 4], r9d
    shr esi, 1
    shr edi, 1
    lea r8, [T + CH_N0]
    mov [r8 + rcx * 4], esi
    lea r8, [T + CH_N1]
    mov [r8 + rcx * 4], edi
    lea r8, [T + CH_LO]
    mov [r8 + rcx * 4], r13d
    lea r8, [T + CH_HI]
    mov [r8 + rcx * 4], r14d
    lea r8, [T + NODE_OUT]
    cmp dword [r8 + rsi * 4], 0
    je .single
    inc dword [T + TC.errors]
.single:
    mov [r8 + rsi * 4], ecx
    jmp .chain_next
.drop:
    test ebx, ebx
    jnz .skipped
    cmp dword [T + TC.normalizing], 1
    jne .skipped
    cmp qword [T + TC.offset], 0
    jne .skipped
    cmp dword [T + TC.setRaw + SET.nc], 2
    jb .skipped
    test byte [T + TC.nseq], 1
    jnz .skipped
    mov dword [T + TC.normalizing], 2
.skipped:
    cmp dword [T + TC.track], 0
    je .drop_mark
    mov eax, esi
    xor eax, edi
    cmp eax, 1
    ja .drop_mark
    cmp r9d, 24
    ja .drop_mark
    call loop_turns
    jc .chain_next
.drop_mark:
    lea r8, [T + EV_T]
    vmovsd xmm0, [r8 + rsi * 8]
    vmovsd xmm1, [r8 + rdi * 8]
    mov eax, edx
    lea ecx, [r9 + 1]
    call mark_range
.chain_next:
    inc ebp
    cmp ebp, [T + TC.nseq]
    jb .chain
    jmp .contour

.trace:
    mov ebx, 1
.trace_chain:
    cmp ebx, [T + TC.nchain]
    jae .done
    lea r8, [T + CH_LO]
    cmp dword [r8 + rbx * 4], 0
    je .trace_next
    mov rax, [T + TC.dst]
    mov edi, [rax + SET.ns]
    mov [T + TC.save + 32], edi
    mov ebp, ebx
.follow:
    cmp edi, SLOTS - 65536
    ja too_complex
    lea r8, [T + CH_N0]
    mov esi, [r8 + rbp * 4]
    mov rdx, [T + TC.dst]
    mov r10, [rdx + SET.x]
    mov r11, [rdx + SET.y]
    lea r8, [T + NODE_X]
    mov eax, [r8 + rsi * 4]
    mov [r10 + rdi * 4], eax
    lea r8, [T + NODE_Y]
    mov eax, [r8 + rsi * 4]
    mov [r11 + rdi * 4], eax
    inc edi
    lea r8, [T + CH_LO]
    mov r13d, [r8 + rbp * 4]
    mov dword [r8 + rbp * 4], 0
    lea r8, [T + CH_HI]
    mov r14d, [r8 + rbp * 4]
    lea r8, [T + CH_START]
    mov eax, [r8 + rbp * 4]
    lea r8, [T + CH_COUNT]
    mov ecx, [r8 + rbp * 4]
    call copy_range
    lea r8, [T + CH_N1]
    mov esi, [r8 + rbp * 4]
    lea r8, [T + NODE_OUT]
    mov ebp, [r8 + rsi * 4]
    test ebp, ebp
    jz .broken
    cmp ebp, ebx
    je .closed
    lea r8, [T + CH_LO]
    cmp dword [r8 + rbp * 4], 0
    jne .follow
.broken:
    inc dword [T + TC.errors]
    jmp .trace_next
.closed:
    mov ecx, edi
    mov eax, [T + TC.save + 32]
    sub ecx, eax
    cmp ecx, 3
    jb .trace_next
    mov rdi, [T + TC.dst]
    jne .finish
    cmp dword [T + TC.track], 0
    je .finish
    cmp dword [T + TC.med_role], ROLE_OUTER
    jne .finish
    cmp r14d, [T + CH_HI + rbx * 4]
    je .finish
    mov r8, [rdi + SET.x]
    mov r9, [rdi + SET.y]
    LOADPT xmm0, r8, r9, rax
    lea edx, [rax + 1]
    LOADPT xmm1, r8, r9, rdx
    inc edx
    LOADPT xmm2, r8, r9, rdx
    vsubpd xmm1, xmm1, xmm0
    vsubpd xmm2, xmm2, xmm0
    vshufpd xmm2, xmm2, xmm2, 1
    vmulpd xmm1, xmm1, xmm2
    vhsubpd xmm1, xmm1, xmm1
    vandpd xmm1, xmm1, [abs_mask]
    vmulsd xmm1, xmm1, [half]
    vucomisd xmm1, [wall_area]
    jb .trace_next
.finish:
    cmp dword [T + TC.save + 36], 0
    jne .finalize
    add ecx, eax
    call .reverse_contour
    sub ecx, eax
.finalize:
    call close_contour
.trace_next:
    inc ebx
    jmp .trace_chain
.done:
    cmp dword [T + TC.normalizing], 2
    jne .result
    mov dword [T + TC.normalizing], 3
    mov dword [T + TC.save + 36], 0
    mov ecx, [T + TC.nev]
    lea rdi, [T + NODE_OUT]
    xor eax, eax
    rep stosd
    jmp .restart
.result:
    mov eax, [T + TC.errors]
    ret

tallest_edge:
    lea r9, [T + RAW_Y]
    mov ecx, r13d
%ifdef AVX2
%include "src-avx2/tallest.inc"
%else
    vpternlogd zmm0, zmm0, zmm0, 0xFF
    vpbroadcastd zmm1, ecx
    vmovdqa32 zmm2, zmm1
    vpaddd zmm1, zmm1, [iota]
    vpbroadcastd zmm3, [int_sixteen]
    mov esi, 8
.scan:
    mov eax, r14d
    sub eax, ecx
    mov edx, 16
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFFFF
    bzhi edx, edx, eax
    kmovw k1, edx
    vmovdqu32 zmm4, [r9 + rcx * 4 + 4]
    vpsubd zmm4, zmm4, [r9 + rcx * 4]
    vpabsd zmm4, zmm4
    vpcmpd k1{k1}, zmm4, zmm0, GT
    vmovdqa32 zmm0{k1}, zmm4
    vmovdqa32 zmm2{k1}, zmm1
    vpaddd zmm1, zmm1, zmm3
    add ecx, 16
    dec esi
    jz .pick
    cmp ecx, r14d
    jb .scan
.pick:
    vmovdqa32 zmm5, zmm0
    HMAXSD mm5, mm6
    vpbroadcastd zmm5, xmm5
    vpcmpd k1, zmm5, zmm0, EQ
    vpcompressd zmm2{k1}{z}, zmm2
    vmovd eax, xmm2
%endif
    ret

middle_winding:
    push r13
    push r14
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    mov ecx, [r8 + rax * 4]
    add ecx, [r8 + rax * 4 + 4]
    mov edx, [r9 + rax * 4]
    add edx, [r9 + rax * 4 + 4]
    mov r13d, ecx
    mov r14d, edx
    call winding
    pop r14
    pop r13
    ret

start_winding:
    lea r8, [T + HEAD]
    lea r9, [T + RAW_X]
    lea r10, [T + RAW_Y]
    mov ecx, r13d
    mov ebp, 64
    xor esi, esi
    xor rdi, rdi
.edge:
    cmp dword [r8 + rcx * 4], 0
    jne .next
    mov eax, [r10 + rcx * 4 + 4]
    sub eax, [r10 + rcx * 4]
    movsxd rax, eax
    imul rax, rax
    cmp rax, rdi
    cmova rdi, rax
    cmova esi, ecx
    dec ebp
    jz .chosen
.next:
    inc ecx
    cmp ecx, r14d
    jb .edge
.chosen:
    test esi, esi
    jz .gap
    push rsi
    mov eax, esi
    call middle_winding
    pop rsi
    lea r11, [T + SEQ_EDGE]
    xor ecx, ecx
.after:
    cmp [r11 + rcx * 4], esi
    ja .found
    inc ecx
    cmp ecx, [T + TC.nseq]
    jb .after
    xor ecx, ecx
.found:
    ret
.gap:
    lea r10, [T + SEQ_EV]
    lea r11, [T + SEQ_EDGE]
    lea r8, [T + EV_T]
    vxorpd xmm3, xmm3, xmm3
    vmovsd xmm4, [minus_one]
    xor ecx, ecx
    xor esi, esi
.gap_event:
    mov eax, [r11 + rcx * 4]
    mov edx, [r10 + rcx * 4]
    vmovsd xmm1, [r8 + rdx * 8]
    vxorpd xmm0, xmm0, xmm0
    test ecx, ecx
    jz .gap_first
    cmp eax, [r11 + rcx * 4 - 4]
    jne .gap_first
    mov edx, [r10 + rcx * 4 - 4]
    vmovsd xmm0, [r8 + rdx * 8]
.gap_first:
    lea r9, [T + RAW_X]
    lea rdi, [T + RAW_Y]
    mov edx, [r9 + rax * 4 + 4]
    sub edx, [r9 + rax * 4]
    vcvtsi2sd xmm5, xmm3, edx
    mov edx, [rdi + rax * 4 + 4]
    sub edx, [rdi + rax * 4]
    vcvtsi2sd xmm6, xmm3, edx
    vmulsd xmm5, xmm5, xmm5
    vfmadd231sd xmm5, xmm6, xmm6
    vsubsd xmm6, xmm1, xmm0
    vmulsd xmm6, xmm6, xmm6
    vmulsd xmm6, xmm5, xmm6
    vucomisd xmm6, xmm4
    jbe .gap_tail
    vmovapd xmm4, xmm6
    vaddsd xmm7, xmm0, xmm1
    mov esi, ecx
    mov ebx, eax
.gap_tail:
    inc ecx
    cmp ecx, [T + TC.nseq]
    jae .tail
    cmp eax, [r11 + rcx * 4]
    je .gap_next
.tail:
    vmovsd xmm0, [one]
    vsubsd xmm6, xmm0, xmm1
    vmulsd xmm6, xmm6, xmm6
    vmulsd xmm5, xmm5, xmm6
    vucomisd xmm5, xmm4
    jbe .gap_next
    vmovapd xmm4, xmm5
    vaddsd xmm7, xmm0, xmm1
    mov esi, ecx
    mov ebx, eax
.gap_next:
    cmp ecx, [T + TC.nseq]
    jae .gap_done
    cmp ecx, 64
    jb .gap_event
.gap_done:
    push rsi
    push r13
    push r14
    mov eax, ebx
    lea r9, [T + RAW_X]
    lea rdi, [T + RAW_Y]
    mov ecx, [r9 + rax * 4]
    mov edx, [r9 + rax * 4 + 4]
    sub edx, ecx
    vcvtsi2sd xmm5, xmm3, edx
    vmulsd xmm5, xmm5, xmm7
    vcvtsd2si edx, xmm5
    lea r13d, [rdx + rcx * 2]
    mov ecx, [rdi + rax * 4]
    mov edx, [rdi + rax * 4 + 4]
    sub edx, ecx
    vcvtsi2sd xmm5, xmm3, edx
    vmulsd xmm5, xmm5, xmm7
    vcvtsd2si edx, xmm5
    lea r14d, [rdx + rcx * 2]
    call winding
    pop r14
    pop r13
    pop rsi
    xor ecx, ecx
    cmp esi, [T + TC.nseq]
    cmovb ecx, esi
    ret

offset:
    mov [T + TC.src], rsi
    mov [T + TC.dst], rdi
    vmovsd [T + TC.offset], xmm0
    mov dword [T + TC.seed], 0
    mov dword [T + TC.tries], 0
.try:
    mov rsi, [T + TC.src]
    call raw_offset
    call resolve
    test eax, eax
    jz .clean
    lock inc dword [stat_retries]
    add dword [T + TC.seed], 7919
    inc dword [T + TC.tries]
    cmp dword [T + TC.tries], 6
    jb .try
    lock inc dword [stat_broken]
.clean:
    cmp dword [T + TC.lazy], 0
    je .tidy
    mov rsi, [T + TC.dst]
    call short_edges
    test eax, eax
    jz .kept
.tidy:
    mov rsi, [T + TC.dst]
    push rsi
    call simplify
    pop rsi
    mov [rsi + SET.nc], eax
    mov [rsi + SET.ns], ecx
.kept:
    ret

short_edges:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov edi, [rsi + SET.nc]
%ifdef AVX2
    vcvtsd2ss xmm5, xmm5, [short_limit2]
    vbroadcastss ymm5, xmm5
%else
    vbroadcastsd zmm5, [short_limit2]
%endif
    xor eax, eax
    xor ebx, ebx
.contour:
    cmp ebx, edi
    jae .done
    mov ecx, [r10 + rbx * 4]
    mov edx, [r11 + rbx * 4]
    inc ebx
.edges:
    vmovdqu ymm0, [r8 + rcx * 4 + 4]
    vmovdqu ymm1, [r9 + rcx * 4 + 4]
    vpsubd ymm0, ymm0, [r8 + rcx * 4]
    vpsubd ymm1, ymm1, [r9 + rcx * 4]
%ifdef AVX2
    vcvtdq2ps ymm0, ymm0
    vcvtdq2ps ymm1, ymm1
    vmulps ymm0, ymm0, ymm0
    vfmadd231ps ymm0, ymm1, ymm1
    vcmpps ymm1, ymm0, ymm5, 1
    vmovmskps esi, ymm1
%else
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm0, zmm0, zmm0
    vfmadd231pd zmm0, zmm1, zmm1
    vcmppd k1, zmm0, zmm5, 1
    kmovb esi, k1
%endif
    mov r12d, 0xFF
    bzhi r12d, r12d, edx
    test esi, r12d
    jnz .found
    add ecx, 8
    sub edx, 8
    jg .edges
    jmp .contour
.found:
    inc eax
.done:
    ret
