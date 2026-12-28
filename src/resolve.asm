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

%include "crossings.asm"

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
    call make_raw_blocks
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
    jnz .crowded
.scan_edge_next:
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
.crowded:
    lea edi, [rbp - 1]
.scan_event:
    mov [r10 + rbp * 4], esi
    mov [r11 + rbp * 4], edx
    inc ebp
    mov esi, [r9 + rsi * 4]
    test esi, esi
    jnz .scan_event
    lea ebx, [rbp - 2]
    cmp ebx, edi
    jne .several
    mov esi, [r10 + rdi * 4]
    mov ebx, [r10 + rdi * 4 + 4]
    vmovsd xmm0, [T + EV_T + rsi * 8]
    vucomisd xmm0, [T + EV_T + rbx * 8]
    mov r12d, esi
    je .several
    cmova esi, ebx
    cmova ebx, r12d
    mov [r10 + rdi * 4], esi
    mov [r10 + rdi * 4 + 4], ebx
    jmp .scan_edge_next
.several:
    push rcx
    push rdx
    mov ecx, ebp
    sub ecx, edi
    cmp ecx, CROWD_LEAST
    jae .crowd
    mov ecx, edi
    lea edx, [rbp - 1]
    mov esi, [r10 + rcx * 4]
    mov ebx, [r10 + rdx * 4]
    vmovsd xmm0, [T + EV_T + rsi * 8]
    vucomisd xmm0, [T + EV_T + rbx * 8]
    jbe .rising
.flip:
    mov esi, [r10 + rcx * 4]
    mov ebx, [r10 + rdx * 4]
    mov [r10 + rcx * 4], ebx
    mov [r10 + rdx * 4], esi
    inc ecx
    dec edx
    cmp ecx, edx
    jb .flip
.rising:
    lea r12d, [rdi + 1]
.sort:
    mov edx, [r10 + r12 * 4]
    vmovsd xmm0, [T + EV_T + rdx * 8]
    mov ebx, r12d
.shift:
    mov ecx, [r10 + rbx * 4 - 4]
    vucomisd xmm0, [T + EV_T + rcx * 8]
    ja .settled
    jb .earlier
    call meets_before
    jnc .settled
.earlier:
    mov [r10 + rbx * 4], ecx
    dec ebx
    cmp ebx, edi
    ja .shift
.settled:
    mov [r10 + rbx * 4], edx
    inc r12d
    cmp r12d, ebp
    jb .sort
    pop rdx
    pop rcx
    jmp .scan_edge_next
.crowd:
    add ecx, ecx
    mov r12d, CROWD_CELLS
    cmp ecx, r12d
    cmova ecx, r12d
    vcvtsi2sd xmm3, xmm3, ecx
    lea r12d, [rcx - 1]
    lea rbx, [T + CROWD_TALLY]
    mov rdx, rbx
    ZERO64
.crowd_clear:
    CLEAR64 rdx
    add rdx, 64
    sub ecx, 16
    ja .crowd_clear
%macro CROWD_CELL 0
    mov edx, [r10 + rsi * 4]
    vmulsd xmm0, xmm3, [T + EV_T + rdx * 8]
    vcvttsd2si ecx, xmm0
    cmp ecx, r12d
    cmova ecx, r12d
%endmacro
    mov esi, edi
.crowd_count:
    CROWD_CELL
    inc dword [rbx + rcx * 4]
    inc esi
    cmp esi, ebp
    jb .crowd_count
    xor esi, esi
    xor ecx, ecx
.crowd_prefix:
    mov edx, [rbx + rcx * 4]
    mov [rbx + rcx * 4], esi
    add esi, edx
    inc ecx
    cmp ecx, r12d
    jbe .crowd_prefix
    push rdi
    mov esi, edi
.crowd_place:
    CROWD_CELL
    mov edi, [rbx + rcx * 4]
    inc dword [rbx + rcx * 4]
    mov [T + CROWD_EV + rdi * 4], edx
    inc esi
    cmp esi, ebp
    jb .crowd_place
    pop rdi
    lea rdx, [r10 + rdi * 4]
    mov ecx, ebp
    sub ecx, edi
    xor esi, esi
.crowd_back:
    WMOVU W0, [T + CROWD_EV + rsi * 4]
    WMOVU [rdx + rsi * 4], W0
    add esi, WIDE / 4
    cmp esi, ecx
    jb .crowd_back
    jmp .rising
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
    mov edi, -1
%ifdef AVX2
%include "src-avx2/plain.inc"
%else
    vpxord zmm0, zmm0, zmm0
    vpxord zmm5, zmm5, zmm5
    vpbroadcastd zmm1, ecx
    vpaddd zmm1, zmm1, [iota]
    vpbroadcastd zmm2, [int_sixteen]
    vpternlogd zmm4, zmm4, zmm4, 0xFF
.edges:
    mov eax, r14d
    sub eax, ecx
    mov edx, 16
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFFFF
    bzhi eax, edx, eax
    kmovw k1, eax
    vpcmpd k1{k1}, zmm5, [r8 + rcx * 4], EQ
    kmovw eax, k1
    bzhi edx, edi, ebp
    pdep eax, edx, eax
    kmovw k1, eax
    popcnt eax, eax
    vmovdqu32 zmm3, [r10 + rcx * 4 + 4]
    vpsubd zmm3, zmm3, [r10 + rcx * 4]
    vpabsd zmm3, zmm3
    vpcmpud k1{k1}, zmm3, zmm0, GT
    vmovdqa32 zmm0{k1}, zmm3
    vmovdqa32 zmm4{k1}, zmm1
    vpaddd zmm1, zmm1, zmm2
    add ecx, 16
    sub ebp, eax
    jz .searched
    cmp ecx, r14d
    jb .edges
.searched:
    vextracti64x4 ymm1, zmm0, 1
    vpmaxud ymm1, ymm1, ymm0
    vextracti128 xmm2, ymm1, 1
    vpmaxud xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0x4E
    vpmaxud xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0xB1
    vpmaxud xmm1, xmm1, xmm2
    vpbroadcastd zmm1, xmm1
    vpcmpd k1, zmm1, zmm0, NE
    vpternlogd zmm4{k1}, zmm4, zmm4, 0xFF
    vextracti64x4 ymm1, zmm4, 1
    vpminud ymm1, ymm1, ymm4
    vextracti128 xmm2, ymm1, 1
    vpminud xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0x4E
    vpminud xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0xB1
    vpminud xmm1, xmm1, xmm2
    vmovd esi, xmm1
%endif
    xor eax, eax
    cmp esi, -1
    cmove esi, eax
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
