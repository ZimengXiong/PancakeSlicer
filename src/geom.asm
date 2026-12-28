%ifdef AVX2
%include "src-avx2/simplify.inc"
%else
%macro WEDGE_POINT 1
    vcvtdq2pd zmm18, [r8 + rcx * 4 + %1 * 4]
    vcvtdq2pd zmm19, [r9 + rcx * 4 + %1 * 4]
    vsubpd zmm18, zmm18, zmm16
    vsubpd zmm19, zmm19, zmm17
    vmulpd zmm20, zmm18, zmm18
    vfmadd231pd zmm20, zmm19, zmm19
%endmacro

%macro WEDGE_SIDES 4
    vrsqrt14pd zmm21, zmm20
    vmulpd zmm21, zmm21, zmm29
    vmulpd zmm22, zmm19, zmm21
    vmulpd zmm21, zmm18, zmm21
    vaddpd zmm%1, zmm18, zmm22
    vsubpd zmm%2, zmm19, zmm21
    vsubpd zmm%3, zmm18, zmm22
    vaddpd zmm%4, zmm19, zmm21
%endmacro

%macro WEDGE_LEFT 1
    vmulpd zmm21, zmm23, zmm19
    vmulpd zmm22, zmm24, zmm18
    vcmppd k2{k1}, zmm21, zmm22, 1
    vmulpd zmm21, zmm25, zmm19
    vmulpd zmm22, zmm26, zmm18
    vcmppd k3{k1}, zmm21, zmm22, 14
    vcmppd k4{k1}, zmm20, zmm27, 1
    korb k2, k2, k3
    korb k2, k2, k4
    kmovb %1, k2
%endmacro

%macro WEDGE_NARROW 0
    vcmppd k5, zmm20, zmm30, 14
    WEDGE_SIDES 0, 1, 2, 3
    kandnb k6, k1, k5
    vmulpd zmm21, zmm1, zmm23
    vmulpd zmm22, zmm0, zmm24
    vcmppd k3{k5}, zmm21, zmm22, 14
    vmulpd zmm21, zmm26, zmm2
    vmulpd zmm22, zmm25, zmm3
    vcmppd k4{k5}, zmm21, zmm22, 14
    korb k3, k3, k6
    korb k4, k4, k6
    korb k1, k1, k5
    vmovapd zmm23{k3}, zmm0
    vmovapd zmm24{k3}, zmm1
    vmovapd zmm25{k4}, zmm2
    vmovapd zmm26{k4}, zmm3
    vmovapd zmm27{k5}, zmm20
%endmacro

%macro KEEP_LANES 0
    kmovb k2, eax
    vmovdqu32 ymm18, [r8 + rcx * 4]
    vmovdqu32 ymm19, [r9 + rcx * 4]
    popcnt eax, eax
    vpcompressd ymm18{k2}{z}, ymm18
    vpcompressd ymm19{k2}{z}, ymm19
    vmovdqu32 [T + KEPT_X + r14 * 4], ymm18
    vmovdqu32 [T + KEPT_Y + r14 * 4], ymm19
    add r14d, eax
%endmacro

simplify:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov [T + SCRATCH], r10
    mov [T + SCRATCH + 8], r11
    mov eax, [rsi + SET.nc]
    mov [T + SCRATCH + 16], eax
    vmovsd xmm13, [T + TC.eps2]
    vxorpd xmm12, xmm12, xmm12
    vbroadcastsd zmm29, [T + TC.eps]
    vbroadcastsd zmm30, xmm13
    vmulsd xmm14, xmm13, [sweep_grow]
    vbroadcastsd zmm31, xmm14
    lea r12, [hops]
    mov edi, 16
    xor ebx, ebx
    xor r13d, r13d
    mov dword [T + TC.streak], 0
.contour:
    cmp ebx, [T + SCRATCH + 16]
    jae .done
    mov r10, [T + SCRATCH]
    mov r11, [T + SCRATCH + 8]
    mov ecx, [r10 + rbx * 4]
    mov ebp, [r11 + rbx * 4]
    inc ebx
    cmp ebp, 3
    jb .contour
    add ebp, ecx
    xor r14d, r14d
    xor edx, edx
    cmp dword [T + TC.streak], 0
    je .window
    mov eax, 1
    KEEP_LANES
    jmp .arc

.window:
    mov r10d, ebp
    sub r10d, ecx
    mov eax, 16
    cmp r10d, eax
    cmova r10d, eax
    mov eax, -1
    bzhi r10d, eax, r10d
    vcvtdq2pd zmm16, [r8 + rcx * 4]
    vcvtdq2pd zmm17, [r9 + rcx * 4]
    WEDGE_POINT 1
    vcmppd k1, zmm20, zmm30, 14
    WEDGE_SIDES 23, 24, 25, 26
    vmovapd zmm27, zmm20
    WEDGE_POINT 2
    WEDGE_LEFT eax
    WEDGE_NARROW
    WEDGE_POINT 3
    WEDGE_LEFT esi
    WEDGE_NARROW
    WEDGE_POINT 4
    WEDGE_LEFT r11d
    shr r10d, 1
    and eax, r10d
    shr r10d, 1
    and esi, r10d
    shr r10d, 1
    and r11d, r10d
    mov r10d, esi
    or r10d, r11d
    andn r10d, eax, r10d
    andn r11d, esi, r11d
    or eax, r11d
    pdep eax, eax, [hop_low]
    pdep r10d, r10d, [hop_high]
    or eax, r10d
    movzx esi, al
    shr eax, 8
    lea esi, [rdx + rsi * 4]
    movzx esi, byte [r12 + rsi]
    mov r10d, esi
    shr r10d, 4
    and r10d, 3
    lea r10d, [r10 + rax * 4]
    movzx r10d, byte [r12 + r10]
    mov r11d, esi
    or r11d, r10d
    test r11b, 0x80
    jnz .stuck
    mov edx, r10d
    shr edx, 4
    shl r10d, 4
    and esi, 15
    movzx eax, r10b
    or eax, esi
    KEEP_LANES
    add ecx, 8
    xor eax, 8
    or eax, edx
    jnz .window

.run:
    mov eax, ebp
    sub eax, ecx
    dec eax
    jle .window
    mov esi, 8
    cmp eax, esi
    cmova eax, esi
    vmovdqu32 ymm16, [r8 + rcx * 4]
    vmovdqu32 ymm17, [r9 + rcx * 4]
    vmovdqu32 ymm22, [r8 + rcx * 4 + 4]
    vmovdqu32 ymm23, [r9 + rcx * 4 + 4]
    vmovdqu32 ymm20, [r8 + rcx * 4 + 8]
    vmovdqu32 ymm21, [r9 + rcx * 4 + 8]
    vpsubd ymm22, ymm22, ymm16
    vpsubd ymm23, ymm23, ymm17
    vpsubd ymm20, ymm20, ymm16
    vpsubd ymm21, ymm21, ymm17
    vcvtdq2pd zmm22, ymm22
    vcvtdq2pd zmm23, ymm23
    vcvtdq2pd zmm20, ymm20
    vcvtdq2pd zmm21, ymm21
    vmulpd zmm24, zmm22, zmm22
    vfmadd231pd zmm24, zmm23, zmm23
    vmulpd zmm25, zmm20, zmm20
    vfmadd231pd zmm25, zmm21, zmm21
    vmulpd zmm26, zmm22, zmm20
    vfmadd231pd zmm26, zmm23, zmm21
    vmulpd zmm27, zmm22, zmm21
    vfnmadd231pd zmm27, zmm23, zmm20
    vmulpd zmm27, zmm27, zmm27
    vmulpd zmm27, zmm27, zmm24
    vmulpd zmm28, zmm26, zmm26
    vmulpd zmm28, zmm28, zmm31
    vcmppd k1, zmm24, zmm30, 14
    vcmppd k2{k1}, zmm27, zmm28, 14
    vcmppd k3{k1}, zmm25, zmm24, 1
    korb k2, k2, k3
    vcmppd k3{k1}, zmm26, zmm12, 1
    korb k2, k2, k3
    kmovb esi, k2
    not esi
    bts esi, eax
    tzcnt esi, esi
    vmovdqu32 [T + KEPT_X + r14 * 4], ymm16
    vmovdqu32 [T + KEPT_Y + r14 * 4], ymm17
    add ecx, esi
    add r14d, esi
    cmp esi, 8
    je .run
    jmp .window

.stuck:
    mov eax, esi
    and eax, 15
    test sil, 0x80
    jnz .halfway
    shl r10d, 4
    movzx r10d, r10b
    or eax, r10d
.halfway:
    bsr esi, eax
    KEEP_LANES
    add ecx, esi
.arc:
    mov esi, ecx
    vpbroadcastd ymm16, [r8 + rcx * 4]
    vpbroadcastd ymm17, [r9 + rcx * 4]
    inc ecx
    vcvtdq2pd zmm16, ymm16
    vcvtdq2pd zmm17, ymm17
    vcvtdq2pd zmm18, [r8 + rcx * 4]
    vcvtdq2pd zmm19, [r9 + rcx * 4]
    vsubpd zmm18, zmm18, zmm16
    vsubpd zmm19, zmm19, zmm17
    vbroadcastsd zmm0, xmm18
    vbroadcastsd zmm1, xmm19
    vbroadcastsd zmm23, [minus_inf_d]
    vbroadcastsd zmm24, [plus_inf_d]
    vpxord zmm27, zmm27, zmm27
    mov r11d, 0xFE
    jmp .arc_points
.arc_next:
    add ecx, 8
    mov r11d, 0xFF
    vcvtdq2pd zmm18, [r8 + rcx * 4]
    vcvtdq2pd zmm19, [r9 + rcx * 4]
    vsubpd zmm18, zmm18, zmm16
    vsubpd zmm19, zmm19, zmm17
.arc_points:
    vmulpd zmm20, zmm18, zmm18
    vfmadd231pd zmm20, zmm19, zmm19
    vrsqrt14pd zmm21, zmm20
    vmulpd zmm21, zmm21, zmm29
    vmulpd zmm22, zmm0, zmm19
    vfnmadd231pd zmm22, zmm1, zmm18
    vmulpd zmm25, zmm0, zmm18
    vfmadd231pd zmm25, zmm1, zmm19
    vdivpd zmm22, zmm22, zmm25
    vbroadcastsd zmm28, [one]
    vmovapd zmm26, zmm28
    vfmadd231pd zmm26, zmm21, zmm22
    vfnmadd231pd zmm28, zmm21, zmm22
    vsubpd zmm2, zmm22, zmm21
    vaddpd zmm3, zmm22, zmm21
    vdivpd zmm2, zmm2, zmm26
    vdivpd zmm3, zmm3, zmm28
    valignq zmm18, zmm2, zmm23, 7
    valignq zmm19, zmm3, zmm24, 7
    vbroadcastsd zmm26, [minus_inf_d]
    vbroadcastsd zmm28, [plus_inf_d]
    valignq zmm23, zmm18, zmm26, 7
    valignq zmm24, zmm19, zmm28, 7
    vmaxpd zmm18, zmm18, zmm23
    vminpd zmm19, zmm19, zmm24
    valignq zmm23, zmm18, zmm26, 6
    valignq zmm24, zmm19, zmm28, 6
    vmaxpd zmm18, zmm18, zmm23
    vminpd zmm19, zmm19, zmm24
    valignq zmm23, zmm18, zmm26, 4
    valignq zmm24, zmm19, zmm28, 4
    vmaxpd zmm18, zmm18, zmm23
    vminpd zmm19, zmm19, zmm24
    vmaxpd zmm23, zmm18, zmm2
    vminpd zmm24, zmm19, zmm3
    valignq zmm27, zmm20, zmm27, 7
    vsubpd zmm18, zmm22, zmm18
    vsubpd zmm19, zmm19, zmm22
    vpandq zmm22, zmm22, [abs_mask]{1to8}
    vcmppd k1, zmm20, zmm27, 13
    vcmppd k1{k1}, zmm22, [one]{1to8}, 2
    vcmppd k1{k1}, zmm25, zmm12, 14
    vcmppd k2{k1}, zmm18, [arc_slack]{1to8}, 14
    vcmppd k2{k2}, zmm19, [arc_slack]{1to8}, 14
    vcmppd k2{k2}, zmm21, [arc_reach]{1to8}, 2
    vcmppd k3{k1}, zmm18, [arc_slack + 8]{1to8}, 1
    vcmppd k4{k1}, zmm19, [arc_slack + 8]{1to8}, 1
    knotb k1, k1
    korb k3, k3, k4
    korb k3, k3, k1
    vmovapd zmm27, zmm20
    kmovb eax, k2
    kmovb edx, k3
    not eax
    tzcnt eax, eax
    mov r10d, ebp
    sub r10d, ecx
    cmp eax, r10d
    ja .arc_end
    cmp eax, 8
    je .arc_next
    and edx, r11d
    bt edx, eax
    jnc .unsure
    lea ecx, [rcx + rax - 1]
    mov r10d, ecx
    sub r10d, esi
    xor edx, edx
    cmp r10d, 3
    jbe .short
.long:
    mov dword [T + TC.streak], 1
    mov eax, [r8 + rcx * 4]
    mov edx, [r9 + rcx * 4]
    mov [T + KEPT_X + r14 * 4], eax
    mov [T + KEPT_Y + r14 * 4], edx
    inc r14d
    jmp .arc
.arc_end:
    vcvtsi2sd xmm2, xmm12, dword [r8 + rbp * 4]
    vcvtsi2sd xmm3, xmm12, dword [r9 + rbp * 4]
    vsubsd xmm2, xmm2, xmm16
    vsubsd xmm3, xmm3, xmm17
    vmulsd xmm4, xmm2, xmm2
    vfmadd231sd xmm4, xmm3, xmm3
    jmp .end
.unsure:
    mov ecx, esi
    mov esi, ecx
    vcvtsi2sd xmm0, xmm12, dword [r8 + rcx * 4]
    vcvtsi2sd xmm1, xmm12, dword [r9 + rcx * 4]
    xor edx, edx
.next:
    inc ecx
    vcvtsi2sd xmm2, xmm12, dword [r8 + rcx * 4]
    vcvtsi2sd xmm3, xmm12, dword [r9 + rcx * 4]
.again:
    vsubsd xmm14, xmm2, xmm0
    vsubsd xmm15, xmm3, xmm1
    vmulsd xmm4, xmm14, xmm14
    vfmadd231sd xmm4, xmm15, xmm15
    test edx, edx
    jz .open
    vmulsd xmm7, xmm5, xmm15
    vmulsd xmm10, xmm6, xmm14
    vucomisd xmm7, xmm10
    jb .corner
    vmulsd xmm7, xmm8, xmm15
    vmulsd xmm10, xmm9, xmm14
    vucomisd xmm7, xmm10
    ja .corner
    vucomisd xmm4, xmm11
    jb .corner
.open:
    cmp ecx, ebp
    je .end
    mov eax, ecx
    vucomisd xmm4, xmm13
    jbe .next
    vmovapd xmm11, xmm4
    vrsqrt14sd xmm7, xmm7, xmm4
    vmulsd xmm7, xmm7, [T + TC.eps]
    vmulsd xmm10, xmm15, xmm7
    vmulsd xmm7, xmm14, xmm7
    test edx, edx
    jnz .narrow
    vaddsd xmm5, xmm14, xmm10
    vsubsd xmm6, xmm15, xmm7
    vsubsd xmm8, xmm14, xmm10
    vaddsd xmm9, xmm15, xmm7
    mov edx, 1
    jmp .next
.narrow:
    vaddsd xmm2, xmm14, xmm10
    vsubsd xmm3, xmm15, xmm7
    vsubsd xmm14, xmm14, xmm10
    vaddsd xmm15, xmm15, xmm7
    vmulsd xmm7, xmm3, xmm5
    vmulsd xmm10, xmm2, xmm6
    vcmpsd k1, xmm7, xmm10, 14
    vmovsd xmm5{k1}, xmm5, xmm2
    vmovsd xmm6{k1}, xmm6, xmm3
    vmulsd xmm7, xmm9, xmm14
    vmulsd xmm10, xmm8, xmm15
    vcmpsd k1, xmm7, xmm10, 14
    vmovsd xmm8{k1}, xmm8, xmm14
    vmovsd xmm9{k1}, xmm9, xmm15
    jmp .next
.corner:
    mov ecx, eax
    xor edx, edx
    sub eax, esi
    cmp eax, 3
    ja .long
.short:
    mov [T + TC.streak], edx
    jmp .window

.end:
    mov ecx, r14d
    vucomisd xmm4, xmm13
    ja .count
    dec ecx
.count:
    cmp ecx, 3
    jb .contour
    mov esi, [T + KEPT_X]
    mov eax, [T + KEPT_Y]
    mov [T + KEPT_X + rcx * 4], esi
    mov [T + KEPT_Y + rcx * 4], eax
    vpbroadcastd zmm20, esi
    vpbroadcastd zmm21, eax
    vpxord zmm22, zmm22, zmm22
    xor esi, esi
.area:
    mov eax, ecx
    sub eax, esi
    mov r14d, 8
    cmp eax, r14d
    cmova eax, r14d
    mov r14d, 0xFF
    bzhi r14d, r14d, eax
    kmovb k1, r14d
    vmovdqu32 ymm16, [T + KEPT_X + rsi * 4]
    vmovdqu32 ymm17, [T + KEPT_Y + rsi * 4]
    vmovdqu32 ymm18, [T + KEPT_X + rsi * 4 + 4]
    vmovdqu32 ymm19, [T + KEPT_Y + rsi * 4 + 4]
    vpsubd ymm16, ymm16, ymm20
    vpsubd ymm17, ymm17, ymm21
    vpsubd ymm18, ymm18, ymm20
    vpsubd ymm19, ymm19, ymm21
    vcvtdq2pd zmm16, ymm16
    vcvtdq2pd zmm17, ymm17
    vcvtdq2pd zmm18, ymm18
    vcvtdq2pd zmm19, ymm19
    vmulpd zmm16, zmm16, zmm19
    vfnmadd231pd zmm16, zmm17, zmm18
    vaddpd zmm22{k1}, zmm22, zmm16
    add esi, 8
    cmp esi, ecx
    jb .area
    vextractf64x4 ymm16, zmm22, 1
    vaddpd ymm16, ymm16, ymm22
    vextractf64x2 xmm17, ymm16, 1
    vaddpd xmm16, xmm16, xmm17
    vunpckhpd xmm17, xmm16, xmm16
    vaddsd xmm16, xmm16, xmm17
    vandpd xmm16, xmm16, [abs_mask]
    vucomisd xmm16, [T + TC.min_area]
    jb .contour
    lea edx, [rdi + rcx]
    xor esi, esi
.place:
    lea eax, [rdi + rsi]
    vmovdqu32 zmm16, [T + KEPT_X + rsi * 4]
    vmovdqu32 zmm17, [T + KEPT_Y + rsi * 4]
    vmovdqu32 [r8 + rax * 4], zmm16
    vmovdqu32 [r9 + rax * 4], zmm17
    add esi, 16
    cmp esi, ecx
    jbe .place
    mov esi, [T + KEPT_X + rcx * 4 - 4]
    mov [r8 + rdi * 4 - 4], esi
    mov esi, [T + KEPT_Y + rcx * 4 - 4]
    mov [r9 + rdi * 4 - 4], esi
    mov r10, [T + SCRATCH]
    mov r11, [T + SCRATCH + 8]
    mov [r10 + r13 * 4], edi
    mov [r11 + r13 * 4], ecx
    inc r13d
    lea edi, [rdx + 17]
    and edi, -16
    jmp .contour
.done:
    mov rsi, [T + SCRATCH]
    mov eax, r13d
    mov ecx, edi
    ret
%endif

%macro SIMPLIFY 1
    lea rsi, [T + TC.%1]
    call simplify
    mov [T + TC.%1 + SET.nc], eax
    mov [T + TC.%1 + SET.ns], ecx
%endmacro

%ifdef AVX2
%include "src-avx2/blocks.inc"
%else
%macro MAKE_BLOCKS 1
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    mov ecx, [rsi + SET.ns]
    shr ecx, 4
    mov [T + TC.nblocks], ecx
    vpbroadcastd zmm30, [int_max]
    vpbroadcastd zmm31, [int_min]
    vpxord zmm29, zmm29, zmm29
    vmovdqa32 xmm28, [odd_lanes]
    mov rdi, rbx
    add ecx, 31
    shr ecx, 4
%%fill:
    vmovdqa64 [rdi + B_X0], zmm30
    vmovdqa64 [rdi + B_Y0], zmm30
    vmovdqa64 [rdi + B_X1], zmm31
    vmovdqa64 [rdi + B_Y1], zmm31
    vmovdqa64 [rdi + B_MASK], zmm29
    add rdi, 64
    dec ecx
    jnz %%fill
    xor ebp, ebp
%if %1
    xor esi, esi
%endif
%%contour:
    cmp ebp, r12d
    jae %%done
    mov edx, [r10 + rbp * 4]
    mov r13d, [r11 + rbp * 4]
    add r13d, edx
    inc ebp
%%block:
    mov ecx, r13d
    sub ecx, edx
    mov eax, 16
    cmp ecx, eax
    cmova ecx, eax
    mov eax, 0xFFFF
    bzhi eax, eax, ecx
    kmovw k1, eax
    mov edi, edx
    shr edi, 4
    mov [rbx + rdi * 4 + B_MASK], eax
    mov eax, [r9 + rdx * 4]
    mov [rbx + rdi * 4 + B_YS], eax
    add ecx, edx
    mov eax, [r9 + rcx * 4]
    mov [rbx + rdi * 4 + B_YE], eax
    vmovdqu32 zmm0, [r8 + rdx * 4]
    vmovdqu32 zmm1, [r8 + rdx * 4 + 4]
    vmovdqu32 zmm2, [r9 + rdx * 4]
    vmovdqu32 zmm3, [r9 + rdx * 4 + 4]
%if %1
    vpcmpd k2{k1}, zmm1, zmm0, LE
    vpcmpd k3{k1}, zmm1, zmm0, GE
    vpcmpd k4{k1}, zmm3, zmm2, LE
    vpcmpd k5{k1}, zmm3, zmm2, GE
    kunpckwd k2, k3, k2
    kunpckwd k4, k5, k4
    kunpckdq k2, k4, k2
    kmovq rax, k2
    mov rcx, rax
    sub rcx, [word_ones]
    andn rcx, rax, rcx
    and rcx, [word_signs]
    mov [T + LOOPS + rsi * 4], edi
    cmp rcx, 1
    adc esi, 0
%endif
    vmovdqa32 zmm4, zmm31
    vmovdqa32 zmm5, zmm31
    vmovdqa32 zmm6, zmm31
    vmovdqa32 zmm7, zmm31
    vpmaxsd zmm4{k1}, zmm0, zmm1
    vpminsd zmm0, zmm0, zmm1
    vpmaxsd zmm6{k1}, zmm2, zmm3
    vpminsd zmm2, zmm2, zmm3
    vpternlogd zmm5{k1}, zmm0, zmm0, 0x55
    vpternlogd zmm7{k1}, zmm2, zmm2, 0x55
    vpunpckldq zmm0, zmm4, zmm5
    vpunpckhdq zmm1, zmm4, zmm5
    vpunpckldq zmm2, zmm6, zmm7
    vpunpckhdq zmm3, zmm6, zmm7
    vpmaxsd zmm0, zmm0, zmm1
    vpmaxsd zmm2, zmm2, zmm3
    vpunpcklqdq zmm1, zmm0, zmm2
    vpunpckhqdq zmm3, zmm0, zmm2
    vpmaxsd zmm1, zmm1, zmm3
    vextracti64x4 ymm0, zmm1, 1
    vpmaxsd ymm0, ymm0, ymm1
    vextracti128 xmm1, ymm0, 1
    vpmaxsd xmm0, xmm0, xmm1
    vpxord xmm0, xmm0, xmm28
    vmovd [rbx + rdi * 4 + B_X1], xmm0
    vpextrd [rbx + rdi * 4 + B_X0], xmm0, 1
    vpextrd [rbx + rdi * 4 + B_Y1], xmm0, 2
    vpextrd [rbx + rdi * 4 + B_Y0], xmm0, 3
    add edx, 16
    cmp edx, r13d
    jb %%block
    jmp %%contour
%%done:
%if %1
    mov [T + TC.nloops], esi
%endif
    ret
%endmacro
%endif

make_blocks:
    MAKE_BLOCKS 0

make_raw_blocks:
    MAKE_BLOCKS 1

make_groups:
    mov r11d, ecx
    xor ecx, ecx
    xor eax, eax
%ifdef AVX2
    vpbroadcastd ymm5, [int_max]
    vpbroadcastd ymm6, [int_min]
    vpxor xmm7, xmm7, xmm7
.group:
    vpcmpeqd ymm4, ymm7, [rbx + rcx * 4 + B_MASK]
    vmovdqu ymm0, [rbx + rcx * 4 + B_X0]
    vmovdqu ymm1, [rbx + rcx * 4 + B_X1]
    vpblendvb ymm1, ymm1, ymm6, ymm4
    vmovdqu ymm2, [rbx + rcx * 4 + B_Y0]
    vpblendvb ymm2, ymm2, ymm5, ymm4
    vmovdqu ymm3, [rbx + rcx * 4 + B_Y1]
    REDUCE_D mm0, mm4, vpminsd
    REDUCE_D mm1, mm4, vpmaxsd
    REDUCE_D mm2, mm4, vpminsd
    REDUCE_D mm3, mm4, vpmaxsd
%else
    vpbroadcastd zmm5, [int_max]
    vpbroadcastd zmm6, [int_min]
.group:
    vmovdqu32 zmm4, [rbx + rcx * 4 + B_MASK]
    vptestmd k1, zmm4, zmm4
    vmovdqu32 zmm0, [rbx + rcx * 4 + B_X0]
    vmovdqa32 zmm1, zmm6
    vmovdqu32 zmm1{k1}, [rbx + rcx * 4 + B_X1]
    vmovdqa32 zmm2, zmm5
    vmovdqu32 zmm2{k1}, [rbx + rcx * 4 + B_Y0]
    vmovdqu32 zmm3, [rbx + rcx * 4 + B_Y1]
    HMINSD mm0, mm4
    HMAXSD mm1, mm4
    HMINSD mm2, mm4
    HMAXSD mm3, mm4
%endif
    vmovd [rdi + rax * 4 + B_X0], xmm0
    vmovd [rdi + rax * 4 + B_X1], xmm1
    vmovd [rdi + rax * 4 + B_Y0], xmm2
    vmovd [rdi + rax * 4 + B_Y1], xmm3
    inc eax
    add ecx, GROUP_LANES
    cmp ecx, r11d
    jb .group
%ifdef AVX2
    vmovdqu [rdi + rax * 4 + B_X0], ymm5
    vmovdqu [rdi + rax * 4 + B_Y1], ymm6
%else
    vmovdqu32 [rdi + rax * 4 + B_X0], zmm5
    vmovdqu32 [rdi + rax * 4 + B_Y1], zmm6
%endif
    ret

raw_offset:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov eax, [rsi + SET.nc]
    mov [T + TC.save], eax
    xor ebx, ebx
    mov dword [T + TC.setRaw + SET.nc], 0
    mov dword [T + TC.setRaw + SET.ns], 16
%ifndef AVX2
    vbroadcastsd zmm31, [T + TC.offset]
    vbroadcastsd zmm30, [one]
    vpbroadcastd zmm28, [jitter_mul]
%endif
    mov eax, [T + TC.tries]
    mov ecx, 1
    cmp eax, ecx
    cmova eax, ecx
    shl eax, 4
    lea rcx, [jitter_table]
%ifdef AVX2
    vmovdqu xmm0, [rcx + rax]
    vmovdqu [T + TC.jitter], xmm0
    mov rax, [T + TC.offset]
    shl rax, 1
    mov edx, [T + TC.track]
    or rax, rdx
    jz .zero_fast
%else
    vmovdqu32 xmm21, [rcx + rax]
    vmovdqu32 [T + TC.jitter], xmm21
    mov rax, [T + TC.offset]
    shl rax, 1
    mov edx, [T + TC.track]
    or rax, rdx
    jz .zero_fast
    vpbroadcastd zmm27, [T + TC.jitter + 8]
    vpbroadcastd zmm26, [T + TC.jitter + 12]
    vpbroadcastd zmm29, [T + TC.jitter]
    vpbroadcastd zmm20, [T + TC.jitter + 4]
    vmovdqu32 zmm25, [iota]
    vbroadcastsd zmm24, [bevel_cos]
    vbroadcastsd zmm23, [spike_cos]
    vpxord zmm22, zmm22, zmm22
%endif
.contour:
    cmp ebx, [T + TC.save]
    jae .done
    mov r12d, [r10 + rbx * 4]
    mov r13d, [r11 + rbx * 4]
    add r13d, r12d
    inc ebx
    mov ecx, r12d
%ifdef AVX2
    vbroadcastsd ymm15, [one]
%endif
    lea rdi, [T + UX]
    lea rbp, [T + UY]
    lea r14, [T + LEN]
%ifdef AVX2
    vmovapd ymm4, ymm15
%else
    vmovapd zmm4, zmm30
%endif
    cmp dword [T + TC.track], 0
    je .direction_nof
.direction:
%ifdef AVX2
%include "src-avx2/direction.inc"
%else
    vmovdqu ymm0, [r8 + rcx * 4 + 4]
    vmovdqu ymm1, [r9 + rcx * 4 + 4]
    vpsubd ymm0, ymm0, [r8 + rcx * 4]
    vpsubd ymm1, ymm1, [r9 + rcx * 4]
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm2, zmm0, zmm0
    vfmadd231pd zmm2, zmm1, zmm1
    vsqrtpd zmm2, zmm2
    vdivpd zmm3, zmm30, zmm2
    vmulpd zmm0, zmm0, zmm3
    vmulpd zmm1, zmm1, zmm3
    vmovupd [rdi + rcx * 8], zmm0
    vmovupd [rbp + rcx * 8], zmm1
    vmovupd [r14 + rcx * 8], zmm2
    vminpd zmm4, zmm4, zmm2
    vcvtpd2ps ymm0, zmm0
    vcvtpd2ps ymm1, zmm1
    vcvtpd2ps ymm2, zmm2
    lea rax, [T + FX]
    vmovups [rax + rcx * 4], ymm0
    lea rax, [T + FY]
    vmovups [rax + rcx * 4], ymm1
    lea rax, [T + FL]
    vmovups [rax + rcx * 4], ymm2
    add ecx, 8
%endif
    cmp ecx, r13d
    jb .direction
    jmp .direction_done
.direction_nof:
%ifdef AVX2
    vmovdqu xmm0, [r8 + rcx * 4 + 4]
    vmovdqu xmm1, [r9 + rcx * 4 + 4]
    vpsubd xmm0, xmm0, [r8 + rcx * 4]
    vpsubd xmm1, xmm1, [r9 + rcx * 4]
    vcvtdq2pd ymm0, xmm0
    vcvtdq2pd ymm1, xmm1
    vmulpd ymm2, ymm0, ymm0
    vfmadd231pd ymm2, ymm1, ymm1
    vsqrtpd ymm2, ymm2
    vdivpd ymm3, ymm15, ymm2
    vmulpd ymm0, ymm0, ymm3
    vmulpd ymm1, ymm1, ymm3
    vmovupd [rdi + rcx * 8], ymm0
    vmovupd [rbp + rcx * 8], ymm1
    vmovupd [r14 + rcx * 8], ymm2
    vminpd ymm4, ymm4, ymm2
    add ecx, 4
%else
    vmovdqu ymm0, [r8 + rcx * 4 + 4]
    vmovdqu ymm1, [r9 + rcx * 4 + 4]
    vpsubd ymm0, ymm0, [r8 + rcx * 4]
    vpsubd ymm1, ymm1, [r9 + rcx * 4]
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm2, zmm0, zmm0
    vfmadd231pd zmm2, zmm1, zmm1
    vsqrtpd zmm2, zmm2
    vdivpd zmm3, zmm30, zmm2
    vmulpd zmm0, zmm0, zmm3
    vmulpd zmm1, zmm1, zmm3
    vmovupd [rdi + rcx * 8], zmm0
    vmovupd [rbp + rcx * 8], zmm1
    vmovupd [r14 + rcx * 8], zmm2
    vminpd zmm4, zmm4, zmm2
    add ecx, 8
%endif
    cmp ecx, r13d
    jb .direction_nof
.direction_done:
%ifdef AVX2
    vxorpd xmm5, xmm5, xmm5
    vcmppd ymm5, ymm4, ymm5, 0
    vmovmskpd eax, ymm5
    test eax, eax
%else
    vptestnmq k1, zmm4, zmm4
    kortestb k1, k1
%endif
    jz .directed
    call .carry
.directed:
    mov rax, [rdi + r13 * 8 - 8]
    mov [rdi + r12 * 8 - 8], rax
    mov rax, [rbp + r13 * 8 - 8]
    mov [rbp + r12 * 8 - 8], rax
    mov rax, [r14 + r13 * 8 - 8]
    mov [r14 + r12 * 8 - 8], rax

    mov esi, [T + TC.setRaw + SET.ns]
    mov [T + TC.save + 8], esi
    mov ecx, r12d
.corner:
%ifdef AVX2
%include "src-avx2/corners.inc"
%else
    vmovupd zmm0, [rdi + rcx * 8 - 8]
    vmovupd zmm1, [rbp + rcx * 8 - 8]
    vmovupd zmm2, [rdi + rcx * 8]
    vmovupd zmm3, [rbp + rcx * 8]
    vmulpd zmm4, zmm0, zmm2
    vfmadd231pd zmm4, zmm1, zmm3
    vmulpd zmm5, zmm0, zmm3
    vfnmadd231pd zmm5, zmm1, zmm2
    vaddpd zmm6, zmm4, zmm30
    vdivpd zmm7, zmm31, zmm6
    vaddpd zmm8, zmm1, zmm3
    vaddpd zmm9, zmm0, zmm2
    vcvtdq2pd zmm10, [r8 + rcx * 4]
    vcvtdq2pd zmm11, [r9 + rcx * 4]
    vmovapd zmm12, zmm10
    vmovapd zmm13, zmm11
    vfnmadd231pd zmm12, zmm7, zmm8
    vfmadd231pd zmm13, zmm7, zmm9
    vmulpd zmm14, zmm7, zmm5
    vcmppd k1, zmm14, zmm22, 14
    vpandq zmm14, zmm14, [abs_mask]{1to8}
    vmovupd zmm15, [r14 + rcx * 8 - 8]
    vminpd zmm15, zmm15, [r14 + rcx * 8]
    vcmppd k2{k1}, zmm14, zmm15, 2
    vcmppd k2{k2}, zmm4, zmm23, 13
    vcmppd k3, zmm4, zmm24, 13
    kandnb k3, k1, k3
    korb k2, k2, k3
    mov eax, r13d
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFF
    bzhi edx, edx, eax
    kmovb eax, k2
    and eax, edx
    cmp eax, edx
    jne .mixed
    vcvtpd2dq ymm12, zmm12
    vcvtpd2dq ymm13, zmm13
    mov eax, esi
    add eax, [T + TC.seed]
    vpbroadcastd ymm16, eax
    vpaddd ymm16, ymm16, ymm25
    vpmulld ymm16, ymm16, ymm28
    vpsrlvd ymm17, ymm16, ymm29
    vpsrlvd ymm18, ymm16, ymm20
    vpandd ymm18, ymm18, ymm27
    vpsubd ymm17, ymm17, ymm26
    vpsubd ymm18, ymm18, ymm26
    vpaddd ymm12, ymm12, ymm17
    vpaddd ymm13, ymm13, ymm18
    lea rax, [T + RAW_X]
    vmovdqu [rax + rsi * 4], ymm12
    lea rax, [T + RAW_Y]
    vmovdqu [rax + rsi * 4], ymm13
    vpbroadcastd ymm17, ecx
    vpaddd ymm17, ymm17, ymm25
    lea rax, [T + RAW_SRC]
    vmovdqu32 [rax + rsi * 4], ymm17
    popcnt edx, edx
    add esi, edx
    add ecx, 8
    cmp ecx, r13d
    jb .corner
    jmp .finish
.mixed:
    kmovb k1, eax
    xor eax, edx
    kmovb k2, eax
    vmovapd zmm14, zmm10
    vmovapd zmm15, zmm11
    vmovapd zmm16, zmm10
    vmovapd zmm17, zmm11
    vfnmadd231pd zmm14, zmm1, zmm31
    vfmadd231pd zmm15, zmm0, zmm31
    vfnmadd231pd zmm16, zmm3, zmm31
    vfmadd231pd zmm17, zmm2, zmm31
    vmulpd zmm7, zmm5, zmm31
    vcmppd k3{k2}, zmm7, zmm22, 14
    kandnb k4, k3, k2
    vmaxpd zmm6, zmm6, [tiny]{1to8}
    vpandq zmm5, zmm5, [abs_mask]{1to8}
    vdivpd zmm5, zmm5, zmm6
    vmovapd zmm6, zmm30
    vfmadd231pd zmm6, zmm5, zmm5
    vsqrtpd zmm6, zmm6
    vaddpd zmm6, zmm6, zmm30
    vdivpd zmm5, zmm5, zmm6
    vpandq zmm6, zmm31, [abs_mask]{1to8}
    vmulpd zmm5, zmm5, zmm6
    vmovapd zmm8, zmm16
    vmovapd zmm9, zmm17
    vfmadd231pd zmm14{k4}, zmm5, zmm0
    vfmadd231pd zmm15{k4}, zmm5, zmm1
    vfnmadd231pd zmm8{k4}, zmm5, zmm2
    vfnmadd231pd zmm9{k4}, zmm5, zmm3
    vmovapd zmm14{k1}, zmm12
    vmovapd zmm15{k1}, zmm13
    vmovapd zmm8{k3}, zmm10
    vmovapd zmm9{k3}, zmm11
    vcvtpd2dq ymm0, zmm14
    vcvtpd2dq ymm1, zmm15
    vcvtpd2dq ymm2, zmm8
    vcvtpd2dq ymm3, zmm9
    vcvtpd2dq ymm4, zmm16
    vcvtpd2dq ymm5, zmm17
    vinserti64x4 zmm0, zmm0, ymm2, 1
    vinserti64x4 zmm1, zmm1, ymm3, 1
    vmovdqa32 zmm6, [corner_low]
    vmovdqa32 ymm8, [corner_high]
    vmovdqa32 zmm7, zmm6
    vmovdqa32 zmm9, zmm8
    vpermi2d zmm6, zmm0, zmm4
    vpermi2d zmm7, zmm1, zmm5
    vpermi2d zmm8, zmm0, zmm4
    vpermi2d zmm9, zmm1, zmm5
    vpbroadcastd zmm10, ecx
    vpaddd zmm11, zmm10, [corner_from]
    vpaddd ymm10, ymm10, [corner_from + 64]
    pdep edx, edx, [corner_slots]
    pdep eax, eax, [corner_slots + 4]
    or edx, eax
    kmovb eax, k3
    pdep eax, eax, [corner_slots + 8]
    or edx, eax
    kmovw k1, edx
    movzx r12d, dx
    popcnt r12d, r12d
    mov eax, edx
    shr eax, 16
    kmovb k2, eax
    popcnt edx, edx
    vpcompressd zmm6{k1}{z}, zmm6
    vpcompressd zmm7{k1}{z}, zmm7
    vpcompressd zmm11{k1}{z}, zmm11
    vpcompressd ymm8{k2}{z}, ymm8
    vpcompressd ymm9{k2}{z}, ymm9
    vpcompressd ymm10{k2}{z}, ymm10
    mov eax, esi
    add eax, [T + TC.seed]
    vpbroadcastd zmm12, eax
    add eax, r12d
    vpbroadcastd ymm13, eax
    add r12d, esi
    vpaddd zmm12, zmm12, zmm25
    vpaddd ymm13, ymm13, ymm25
    vpmulld zmm12, zmm12, zmm28
    vpmulld ymm13, ymm13, ymm28
    vpsrlvd zmm14, zmm12, zmm29
    vpsrlvd ymm15, ymm13, ymm29
    vpsrlvd zmm12, zmm12, zmm20
    vpsrlvd ymm13, ymm13, ymm20
    vpandd zmm12, zmm12, zmm27
    vpandd ymm13, ymm13, ymm27
    vpsubd zmm6, zmm6, zmm26
    vpsubd ymm8, ymm8, ymm26
    vpsubd zmm7, zmm7, zmm26
    vpsubd ymm9, ymm9, ymm26
    vpaddd zmm6, zmm6, zmm14
    vpaddd ymm8, ymm8, ymm15
    vpaddd zmm7, zmm7, zmm12
    vpaddd ymm9, ymm9, ymm13
    vmovdqu32 [T + RAW_X + rsi * 4], zmm6
    vmovdqu32 [T + RAW_Y + rsi * 4], zmm7
    vmovdqu32 [T + RAW_SRC + rsi * 4], zmm11
    vmovdqu [T + RAW_X + r12 * 4], ymm8
    vmovdqu [T + RAW_Y + r12 * 4], ymm9
    vmovdqu [T + RAW_SRC + r12 * 4], ymm10
    add esi, edx
    add ecx, 8
%endif
    cmp ecx, r13d
    jb .corner
.finish:
    mov eax, [T + TC.save + 8]
    mov ecx, esi
    sub ecx, eax
    push r8
    push r9
    push rdi
    lea rdi, [T + TC.setRaw]
    call close_contour
    pop rdi
    pop r9
    pop r8
    jmp .contour
.carry:
    vxorpd xmm0, xmm0, xmm0
    vxorpd xmm1, xmm1, xmm1
    mov ecx, r13d
.carry_from:
    cmp ecx, r12d
    je .carry_all
    dec ecx
    cmp qword [r14 + rcx * 8], 0
    je .carry_from
    vmovsd xmm0, [rdi + rcx * 8]
    vmovsd xmm1, [rbp + rcx * 8]
.carry_all:
    mov ecx, r12d
.carry_edge:
    cmp qword [r14 + rcx * 8], 0
    je .carry_set
    vmovsd xmm0, [rdi + rcx * 8]
    vmovsd xmm1, [rbp + rcx * 8]
    jmp .carry_next
.carry_set:
    vmovsd [rdi + rcx * 8], xmm0
    vmovsd [rbp + rcx * 8], xmm1
    cmp dword [T + TC.track], 0
    je .carry_next
    vcvtsd2ss xmm2, xmm0, xmm0
    lea rax, [T + FX]
    vmovss [rax + rcx * 4], xmm2
    vcvtsd2ss xmm2, xmm1, xmm1
    lea rax, [T + FY]
    vmovss [rax + rcx * 4], xmm2
.carry_next:
    inc ecx
    cmp ecx, r13d
    jb .carry_edge
    ret
.zero_fast:
%ifdef AVX2
    vpbroadcastd ymm10, [jitter_mul]
    vpbroadcastd ymm11, [T + TC.jitter]
    vpbroadcastd ymm12, [T + TC.jitter + 4]
    vpbroadcastd ymm13, [T + TC.jitter + 8]
    vpbroadcastd ymm14, [T + TC.jitter + 12]
    vmovdqu ymm15, [iota]
%else
    vpbroadcastd zmm28, [jitter_mul]
    vpbroadcastd zmm29, [T + TC.jitter]
    vpbroadcastd zmm20, [T + TC.jitter + 4]
    vpbroadcastd zmm27, [T + TC.jitter + 8]
    vpbroadcastd zmm26, [T + TC.jitter + 12]
    vmovdqu32 zmm25, [iota]
%endif
    lea rbp, [T + RAW_X]
    lea r14, [T + RAW_Y]
.zero_contour:
    cmp ebx, [T + TC.save]
    jae .done
    mov r12d, [r10 + rbx * 4]
    mov r13d, [r11 + rbx * 4]
    add r13d, r12d
    inc ebx
    mov esi, [T + TC.setRaw + SET.ns]
    mov [T + TC.save + 8], esi
    mov ecx, r12d
.zero_loop:
    mov eax, esi
    add eax, [T + TC.seed]
%ifdef AVX2
    vmovd xmm0, eax
    vpbroadcastd ymm0, xmm0
    vpaddd ymm0, ymm0, ymm15
    vpmulld ymm0, ymm0, ymm10
    vpsrlvd ymm1, ymm0, ymm11
    vpsrlvd ymm2, ymm0, ymm12
    vpand ymm2, ymm2, ymm13
    vpsubd ymm1, ymm1, ymm14
    vpsubd ymm2, ymm2, ymm14
    vpaddd ymm1, ymm1, [r8 + rcx * 4]
    vpaddd ymm2, ymm2, [r9 + rcx * 4]
    vmovdqu [rbp + rsi * 4], ymm1
    vmovdqu [r14 + rsi * 4], ymm2
    mov eax, r13d
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    add esi, eax
    add ecx, 8
%else
    vpbroadcastd zmm0, eax
    vpaddd zmm0, zmm0, zmm25
    vpmulld zmm0, zmm0, zmm28
    vpsrlvd zmm1, zmm0, zmm29
    vpsrlvd zmm2, zmm0, zmm20
    vpandd zmm2, zmm2, zmm27
    vpsubd zmm1, zmm1, zmm26
    vpsubd zmm2, zmm2, zmm26
    vpaddd zmm1, zmm1, [r8 + rcx * 4]
    vpaddd zmm2, zmm2, [r9 + rcx * 4]
    vmovdqu32 [rbp + rsi * 4], zmm1
    vmovdqu32 [r14 + rsi * 4], zmm2
    mov eax, r13d
    sub eax, ecx
    mov edx, 16
    cmp eax, edx
    cmova eax, edx
    add esi, eax
    add ecx, 16
%endif
    cmp ecx, r13d
    jb .zero_loop
    mov eax, [T + TC.save + 8]
    mov ecx, esi
    sub ecx, eax
    push r8
    push r9
    lea rdi, [T + TC.setRaw]
    call close_contour
    pop r9
    pop r8
    jmp .zero_contour
.done:
    ret
reject_collapsed:
    mov r8, [r12 + SET.x]
    mov r9, [r12 + SET.y]
    mov r10, [r12 + SET.cs]
    mov r11, [r12 + SET.cn]
    mov rax, [T + TC.parent]
    mov r13, [rax + SET.x]
    mov r14, [rax + SET.y]
    vmovsd xmm0, [T + TC.save + 128]
    vmulsd xmm0, xmm0, [half]
    vcvtsd2si ebp, xmm0
    xor ebx, ebx
    xor edi, edi
.loop:
    cmp ebx, [r12 + SET.nc]
    jae .done
    mov eax, [r10 + rbx * 4]
    mov ecx, [r11 + rbx * 4]
    inc ebx
    cmp ecx, 8
    ja .keep
    lea edx, [rcx + rax]
    mov esi, eax
    vmovd xmm0, [r8 + rax * 4]
    vpinsrd xmm0, xmm0, [r9 + rax * 4], 1
    vmovdqa xmm1, xmm0
.bounds:
    vmovd xmm2, [r8 + rsi * 4]
    vpinsrd xmm2, xmm2, [r9 + rsi * 4], 1
    vpminsd xmm0, xmm0, xmm2
    vpmaxsd xmm1, xmm1, xmm2
    inc esi
    cmp esi, edx
    jb .bounds
    vpsubd xmm1, xmm1, xmm0
    vmovd esi, xmm1
    shr esi, 1
    cmp esi, ebp
    ja .keep
    vpextrd esi, xmm1, 1
    shr esi, 1
    cmp esi, ebp
    ja .keep
    vpaddd xmm1, xmm1, xmm0
    vpaddd xmm1, xmm1, xmm0
    vpsrad xmm1, xmm1, 1
    mov rdx, [T + TC.parent]
    mov esi, [rdx + SET.nc]
    push rbx
    push rdi
    vpshufd xmm2, xmm1, 0x55
    vpbroadcastd W3, xmm1
    vpbroadcastd W4, xmm2
%ifdef AVX2
    lea ebx, [rbp - 1]
    SPLATD mm5, ebx
    test ebp, ebp
    jz .clear
%else
    vpbroadcastd zmm5, ebp
    push rcx
    mov ecx, 0xFFFF
%endif
.parent:
    dec esi
    js .distant
    mov rbx, [rdx + SET.cs]
    mov edi, [rbx + rsi * 4]
    mov rbx, [rdx + SET.cn]
    mov ebx, [rbx + rsi * 4]
.match:
%ifdef AVX2
    SPLATD mm6, ebx
    vpcmpgtd ymm6, ymm6, [iota]
    vmovdqu ymm0, [r13 + rdi * 4]
    vmovdqu ymm2, [r14 + rdi * 4]
    vpsubd ymm0, ymm0, ymm3
    vpsubd ymm2, ymm2, ymm4
    vpabsd ymm0, ymm0
    vpabsd ymm2, ymm2
    vpmaxsd ymm0, ymm0, ymm2
    vpminud ymm2, ymm0, ymm5
    vpcmpeqd ymm0, ymm0, ymm2
    vptest ymm0, ymm6
    jnz .reject
%else
    cmp ebx, 16
    jae .whole
    bzhi ecx, ecx, ebx
.whole:
    kmovw k1, ecx
    vmovdqu32 zmm0, [r13 + rdi * 4]
    vmovdqu32 zmm2, [r14 + rdi * 4]
    vpsubd zmm0, zmm0, zmm3
    vpsubd zmm2, zmm2, zmm4
    vpabsd zmm0, zmm0
    vpabsd zmm2, zmm2
    vpmaxsd zmm0, zmm0, zmm2
    vpcmpud k1{k1}, zmm0, zmm5, LT
    kortestw k1, k1
    jnz .touched
    mov ecx, 0xFFFF
%endif
    add edi, WIDE / 4
    sub ebx, WIDE / 4
    ja .match
    jmp .parent
%ifndef AVX2
.touched:
    pop rcx
%endif
.reject:
    pop rdi
    pop rbx
    jmp .loop
.distant:
%ifndef AVX2
    pop rcx
%endif
.clear:
    pop rdi
    pop rbx
.keep:
    mov [r10 + rdi * 4], eax
    mov [r11 + rdi * 4], ecx
    inc edi
    jmp .loop
.done:
    mov [r12 + SET.nc], edi
    ret
