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
    xor edx, edx
    xor ecx, ecx
.scan:
    vpcmpd k1, zmm17, [r10 + rcx * 4 + B_Y0], GE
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
    kmovw k6, r11d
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
    cmp ecx, [T + TC.nblocks]
    jb .scan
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

add_event:
    lea rdi, [T + EV_T]
    lea r8, [T + EV_NEXT]
    lea rsi, [T + HEAD]
    lea rsi, [rsi + rax * 4]
.walk:
    mov ecx, [rsi]
    test ecx, ecx
    jz .insert
    vucomisd FP_TEMP, [rdi + rcx * 8]
    jb .insert
    lea rsi, [r8 + rcx * 4]
    jmp .walk
.insert:
    mov [r8 + rdx * 4], ecx
    mov [rsi], edx
    vmovsd [rdi + rdx * 8], FP_TEMP
    ret

%ifdef AVX2
%include "src-avx2/crossings.inc"
%else
find_crossings:
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    lea rbx, [T + RAW_BLOCKS]
    mov r10d, [T + TC.nblocks]
    mov dword [T + TC.nev], 1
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
    mov r11d, ebp
    and r11d, -16
    mov ecx, ebp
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
.reload:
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
    vpbroadcastd zmm12, [r8 + rax * 4]
    vpbroadcastd zmm13, [r8 + rax * 4 + 4]
    vpbroadcastd zmm14, [r9 + rax * 4]
    vpbroadcastd zmm15, [r9 + rax * 4 + 4]
    vpminsd zmm16, zmm12, zmm13
    vpmaxsd zmm17, zmm12, zmm13
    vpminsd zmm18, zmm14, zmm15
    vpmaxsd zmm19, zmm14, zmm15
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
    jnz .exact
    test r13d, r13d
    jnz .edge
    jmp .pair_next
.exact:
    call test_edges
    test r13d, r13d
    jnz .reload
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

test_edges:
    mov [T + SCRATCH + 512], edx
    mov [T + SCRATCH + 516], eax
    vpsubd zmm0, zmm4, zmm12
    vpsubd zmm1, zmm6, zmm14
    vpsubd zmm2, zmm5, zmm12
    vpsubd zmm3, zmm7, zmm14
    vpsubd zmm16, zmm13, zmm4
    vpsubd zmm17, zmm15, zmm6
    vpsubd zmm13, zmm13, zmm12
    vpsubd zmm15, zmm15, zmm14
    vpsubd zmm5, zmm5, zmm4
    vpsubd zmm7, zmm7, zmm6
    vcvtdq2pd zmm18, ymm13
    vcvtdq2pd zmm19, ymm15
    vcvtdq2pd zmm12, ymm12
    vcvtdq2pd zmm14, ymm14
    xor edi, edi
.half:
    kmovb k1, edx
    kortestb k1, k1
    jz .half_next
    vcvtdq2pd zmm4, ymm0
    vcvtdq2pd zmm6, ymm1
    vcvtdq2pd zmm8, ymm2
    vcvtdq2pd zmm9, ymm3
    vcvtdq2pd zmm10, ymm5
    vcvtdq2pd zmm11, ymm7
    vcvtdq2pd zmm28, ymm16
    vcvtdq2pd zmm29, ymm17
    vmulpd zmm30, zmm18, zmm6
    vfnmadd231pd zmm30, zmm19, zmm4
    vmulpd zmm8, zmm19, zmm8
    vfmsub231pd zmm8, zmm18, zmm9
    vmulpd zmm9, zmm11, zmm4
    vfnmadd231pd zmm9, zmm10, zmm6
    vmulpd zmm10, zmm10, zmm29
    vfnmadd231pd zmm10, zmm11, zmm28
    vpxorq zmm31, zmm31, zmm31
    vcmppd k2, zmm30, zmm31, 14
    vcmppd k3, zmm8, zmm31, 14
    vcmppd k4, zmm9, zmm31, 14
    vcmppd k5, zmm10, zmm31, 14
    kxorb k2, k2, k3
    kxorb k4, k4, k5
    kandb k2, k2, k4
    kandb k2, k2, k1
    kortestb k2, k2
    jz .half_next
    vsubpd zmm11, zmm9, zmm10
    vdivpd zmm11, zmm9, zmm11
    vsubpd zmm28, zmm30, zmm8
    vdivpd zmm28, zmm30, zmm28
    vmovapd zmm29, zmm11
    vfmadd213pd zmm29, zmm18, zmm12
    vmovapd zmm31, zmm11
    vfmadd213pd zmm31, zmm19, zmm14
    vmovapd [T + SCRATCH], zmm11
    vmovapd [T + SCRATCH + 64], zmm28
    vcvtpd2dq ymm29, zmm29
    vcvtpd2dq ymm31, zmm31
    vmovdqa32 [T + SCRATCH + 128], ymm29
    vmovdqa32 [T + SCRATCH + 160], ymm31
    kmovb eax, k3
    mov [T + SCRATCH + 520], eax
    kmovb eax, k5
    mov [T + SCRATCH + 524], eax
    push rsi
    push r8
    push r9
    push rdi
    push r11
    push r10
    push r13
    push r12
    push rbx
    mov r10d, edi
    kmovb r11d, k2
.hit:
    tzcnt ebx, r11d
    blsr r11d, r11d
    mov r12d, [T + SCRATCH + 516]
    lea r13d, [r14 + rbx]
    add r13d, r10d
    lea r8, [T + RAW_X]
    lea r9, [T + RAW_Y]
    mov eax, [r8 + r13 * 4 + 4]
    cmp eax, [r8 + r12 * 4]
    jne .apart
    mov eax, [r9 + r13 * 4 + 4]
    cmp eax, [r9 + r12 * 4]
    je .hit_next
.apart:
    mov eax, [T + TC.nev]
    cmp eax, NODES - 2
    jae too_complex
    inc dword [T + TC.nev]
    mov ecx, [T + SCRATCH + 128 + rbx * 4]
    lea r8, [T + NODE_X]
    mov [r8 + rax * 4], ecx
    mov ecx, [T + SCRATCH + 160 + rbx * 4]
    lea r8, [T + NODE_Y]
    mov [r8 + rax * 4], ecx
    lea r8, [T + NODE_OUT]
    mov dword [r8 + rax * 4], 0
    lea r8, [T + EV_SIGN]
    lea edx, [rax * 2]
    xor ecx, ecx
    bt [T + SCRATCH + 524], ebx
    adc ecx, ecx
    lea ecx, [rcx * 2 - 1]
    mov [r8 + rdx * 4], ecx
    xor ecx, ecx
    bt [T + SCRATCH + 520], ebx
    adc ecx, ecx
    lea ecx, [rcx * 2 - 1]
    mov [r8 + rdx * 4 + 4], ecx
    push rdx
    mov eax, r12d
    vmovsd xmm30, [T + SCRATCH + rbx * 8]
    call add_event
    pop rdx
    inc edx
    mov eax, r13d
    vmovsd xmm30, [T + SCRATCH + 64 + rbx * 8]
    call add_event
.hit_next:
    test r11d, r11d
    jnz .hit
    pop rbx
    pop r12
    pop r13
    pop r10
    pop r11
    pop rdi
    pop r9
    pop r8
    pop rsi
.half_next:
    test edi, edi
    jnz .done
    mov edi, 8
    mov edx, [T + SCRATCH + 512]
    shr edx, 8
    vextracti64x4 ymm0, zmm0, 1
    vextracti64x4 ymm1, zmm1, 1
    vextracti64x4 ymm2, zmm2, 1
    vextracti64x4 ymm3, zmm3, 1
    vextracti64x4 ymm5, zmm5, 1
    vextracti64x4 ymm7, zmm7, 1
    vextracti64x4 ymm16, zmm16, 1
    vextracti64x4 ymm17, zmm17, 1
    jmp .half
.done:
    ret
%endif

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
    lea rbx, [T + RAW_BLOCKS]
    lea rsi, [T + TC.setRaw]
    call make_blocks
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
    cmp dword [T + TC.track], 0
    je .cleared
    mov rax, [T + TC.src]
    mov ecx, [rax + SET.ns]
    add ecx, 63
    shr ecx, 6
    lea rdi, [T + FLAG]
.clear_flags:
    CLEAR64 rdi
    add rdi, 64
    dec ecx
    jnz .clear_flags
.cleared:
    call find_crossings
    mov rax, [T + TC.dst]
    mov dword [rax + SET.nc], 0
    mov dword [rax + SET.ns], 16
    mov dword [T + TC.nchain], 1
    mov dword [T + TC.errors], 0
    mov dword [T + TC.dropped], 0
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
.scan_event:
    mov [r10 + rbp * 4], esi
    mov [r11 + rbp * 4], edx
    inc ebp
    mov esi, [r9 + rsi * 4]
    test esi, esi
    jnz .scan_event
    test eax, eax
    jnz .scan_edge
.scan_next:
    add ecx, 16
    cmp ecx, r14d
    jb .scan
    mov [T + TC.nseq], ebp
    test ebp, ebp
    jnz .cut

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
    cmp ebx, 1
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
    call close_contour
.trace_next:
    inc ebx
    jmp .trace_chain
.done:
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
    vmulsd xmm5, xmm5, xmm6
    vucomisd xmm5, xmm4
    jbe .gap_next
    vmovapd xmm4, xmm5
    vaddsd xmm7, xmm0, xmm1
    mov esi, ecx
.gap_next:
    inc ecx
    cmp ecx, [T + TC.nseq]
    jae .gap_done
    cmp ecx, 64
    jb .gap_event
.gap_done:
    push rsi
    push r13
    push r14
    mov eax, [r11 + rsi * 4]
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
    mov ecx, esi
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
