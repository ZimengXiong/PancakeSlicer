record_bridge_need:
    mov eax, [T + TC.layer]
    imul r8d, eax, LAYER_BYTES
    add r8, [layers]
    and eax, 1
    mov [r8 + LAYER.dir], eax
    xor r13d, r13d
    test r10d, r10d
    setz [r8 + LAYER.grounded]
    jz .done
.block:
    dec r10d
    mov eax, [T + NEED_LIST + r10 * 4]
    add rax, rdi
    lea r9, [rax + NEED_BLOCK]
.score:
    mov rsi, [rax]
    test rsi, rsi
    jz .next
    and rsi, [rax + r14]
    and rsi, [rax + r14 * 2]
    mov rdx, rsi
    shr rdx, 1
    and rdx, rsi
    mov rsi, rdx
    shr rdx, 2
    and rdx, rsi
    popcnt rdx, rdx
    add r13d, edx
    cmp r13d, 12
    jae .done
.next:
    add rax, 8
    cmp rax, r9
    jb .score
    test r10d, r10d
    jnz .block
.done:
    mov [r8 + LAYER.score], r13d
    ret

prepare_core:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    xor ebx, ebx
    mov eax, [T + TC.direction]
    mov [T + TC.axes], ebx
    mov [T + TC.scoring], ebx
    cmp r13d, 12
    jb .contour
    cmp dword [T + TC.grounded], 0
    jne .contour
    mov dword [T + TC.scoring], 1
.contour:
    mov ecx, [r10 + rbx * 4]
    mov edx, [r11 + rbx * 4]
    add edx, ecx
    xor edi, edi
.edge:
    mov [T + RAW_SRC + rcx * 4], ebx
    movsxd rax, dword [r8 + rcx * 4]
    movsxd rbp, dword [r9 + rcx * 4 + 4]
    imul rax, rbp
    add rdi, rax
    movsxd rax, dword [r9 + rcx * 4]
    movsxd rbp, dword [r8 + rcx * 4 + 4]
    imul rax, rbp
    sub rdi, rax
    inc ecx
    cmp ecx, edx
    jb .edge
    mov rax, 300000000000
    cmp rdi, rax
    setb [T + FLAG + rbx]
    mov eax, [T + TC.direction]
    mov [T + RAW_X + rbx * 4], eax
    mov qword [T + UY + rbx * 8], 0
    mov [T + RAW_Y + rbx * 4], ebx
    test rdi, rdi
    jns .next
    mov dword [T + RAW_Y + rbx * 4], -1
.next:
    inc ebx
    cmp ebx, [rsi + SET.nc]
    jb .contour
    ret

score_bridges:
    mov rsi, [T + TC.core]
    mov ecx, [rsi + SET.nc]
    lea rdi, [T + UX]
    xor eax, eax
    rep stosq
    xor ebx, ebx
.stroke:
    cmp ebx, [T + TC.nsolid]
    jae .choose
    cmp dword [T + SO_KIND + rbx * 4], ROLE_BRIDGE
    jne .next
    mov edx, [T + SO_IA + rbx * 4]
    mov eax, [T + SO_B + rbx * 4]
    sub eax, [T + SO_A + rbx * 4]
    cmp dword [T + TC.dir], 2
    jae .axial
    vcvtsi2sd xmm0, xmm0, eax
    vdivsd xmm0, xmm0, [root2]
    vcvtsd2si eax, xmm0
.axial:
    cmp dword [T + SO_IB + rbx * 4], 3
    je .held
    neg eax
    cdqe
.held:
    add [T + UX + rdx * 8], rax
.next:
    inc ebx
    jmp .stroke
.choose:
    mov edx, [T + TC.dir]
    mov ecx, [rsi + SET.nc]
.loop:
    dec ecx
    mov rax, [T + UX + rcx * 8]
    cmp rax, [T + UY + rcx * 8]
    jle .skip
    mov [T + UY + rcx * 8], rax
    mov [T + RAW_X + rcx * 4], edx
.skip:
    test ecx, ecx
    jnz .loop
    ret

%define FIXED_BITS 19
%define WALL_BITS FLAG
%ifdef AVX2
%include "src-avx2/walls.inc"
%else
%macro WALL_CONSTANTS 0
    vbroadcastsd zmm16, [cell_inv]
    vbroadcastsd zmm17, [half]
    vbroadcastsd zmm18, [one]
    vbroadcastsd zmm19, [four]
    lea eax, [r14 * 8]
    vpbroadcastd zmm20, eax
    imul eax, [raster_y]
    add eax, [raster_x]
    vpbroadcastd zmm21, eax
    vpbroadcastd zmm22, [int_one]
    vmovdqu32 zmm23, [weave]
    vmovdqu32 zmm24, [weave_edges]
    vmovdqu32 zmm25, [weave_four]
    vpaddd zmm26, zmm25, [int_four]{1to16}
    vbroadcasti32x4 zmm27, [iota]
    vmovdqu32 zmm28, [edge_four]
    vpbroadcastd zmm29, [int_eight]
    vbroadcastsd zmm30, [two]
    vaddpd zmm31, zmm19, zmm19
%endmacro
%macro LOOK_UP 2
    vpmulld zmm%2, zmm%2, zmm20
    vpaddd zmm%1, zmm%1, zmm%2
    vpsubd zmm%1, zmm%1, zmm21
%endmacro
%macro LOOK_DOWN 1
    vpsrld zmm4, zmm%1, 5
    kmovw k5, k4
    vpgatherdd zmm5{k5}, [rdi + zmm4 * 4]
    vprorvd zmm5, zmm5, zmm%1
    vptestmd k6{k4}, zmm5, zmm22
    kandnw k7, k6, k4
    kmovw eax, k6
    or r13d, eax
    kmovw eax, k7
    or r11d, eax
    vmovdqa32 zmm%1{k7}{z}, zmm%1
%endmacro
%macro STEP_PAIR 1
    vaddpd zmm%1, zmm0, zmm6
    vaddpd zmm9, zmm2, zmm7
    vaddpd zmm0, zmm0, zmm1
    vaddpd zmm2, zmm2, zmm3
    vaddpd zmm10, zmm0, zmm6
    vaddpd zmm11, zmm2, zmm7
    vcvttpd2dq ymm%1, zmm%1
    vcvttpd2dq ymm9, zmm9
    vcvttpd2dq ymm10, zmm10
    vcvttpd2dq ymm11, zmm11
    vinserti64x4 zmm%1, zmm%1, ymm10, 1
    vinserti64x4 zmm9, zmm9, ymm11, 1
    LOOK_UP %1, 9
%endmacro
%macro NEXT_PAIR 1
    vaddpd zmm0, zmm0, zmm1
    vaddpd zmm2, zmm2, zmm3
    vpaddd zmm14, zmm14, [int_two]{1to16}
    vpcmpd k4, zmm15, zmm14, GT
    STEP_PAIR %1
    LOOK_DOWN %1
%endmacro
%macro PUT_SAMPLES 3
    vpermd zmm4, zmm%2, zmm15
    vpcmpd k4, zmm4, %3, GT
    vpbroadcastd zmm5, esi
    vpaddd zmm5, zmm5, zmm%2
    vpaddd zmm5, zmm5, zmm22
    vpcompressd zmm%1{k4}{z}, zmm%1
    vpcompressd zmm5{k4}{z}, zmm5
    vmovdqu32 [T + RAW_SRC + r10 * 4], zmm%1
    vmovdqu32 [T + RAW_X + r10 * 4], zmm5
    kmovw eax, k4
    popcnt eax, eax
    add r10d, eax
%endmacro
%macro SHORT_EDGES 0
    mov ecx, ebp
    sub ecx, esi
    jle .sampled
    mov eax, 8
    cmp ecx, eax
    cmova ecx, eax
    mov eax, 0xFF
    bzhi eax, eax, ecx
    kmovb k1, eax
    vcvtdq2pd zmm0, [r8 + rsi * 4]
    vcvtdq2pd zmm1, [r8 + rsi * 4 + 4]
    vcvtdq2pd zmm2, [r9 + rsi * 4]
    vcvtdq2pd zmm3, [r9 + rsi * 4 + 4]
    vmulpd zmm0, zmm0, zmm16
    vmulpd zmm1, zmm1, zmm16
    vmulpd zmm2, zmm2, zmm16
    vmulpd zmm3, zmm3, zmm16
    vsubpd zmm1, zmm1, zmm0
    vsubpd zmm3, zmm3, zmm2
    vmulpd zmm4, zmm1, zmm1
    vmulpd zmm5, zmm3, zmm3
    vaddpd zmm4, zmm4, zmm5
    vsqrtpd zmm5, zmm4
    vrndscalepd zmm5, zmm5, 11
    vaddpd zmm5, zmm5, zmm18
    vcmppd k2, zmm4, zmm19, 1
    vmovapd zmm5{k2}, zmm30
    vcmppd k2, zmm4, zmm18, 1
    vmovapd zmm5{k2}, zmm18
    vcmppd k3{k1}, zmm5, zmm31, 14
    kortestb k3, k3
    jz %%all
    kmovb edx, k3
    tzcnt ecx, edx
    jz .long
    bzhi eax, eax, ecx
    kmovb k1, eax
%%all:
    vdivpd zmm1, zmm1, zmm5
    vdivpd zmm3, zmm3, zmm5
    vcvttpd2dq ymm15{k1}{z}, zmm5
    vinserti64x4 zmm15, zmm15, ymm15, 1
    vpsrldq zmm14, zmm22, 16
    vinserti64x4 zmm14, zmm14, ymm22, 1
    vpcmpd k4, zmm15, zmm14, GT
    vmulpd zmm6, zmm1, zmm17
    vmulpd zmm7, zmm3, zmm17
    STEP_PAIR 8
    LOOK_DOWN 8
    vpcmpd k2, ymm15, [int_two]{1to8}, GT
    kortestb k2, k2
    jnz %%longer
    kmovw edx, k4
    movzx eax, dl
    shr edx, 8
    pdep eax, eax, r12d
    pdep edx, edx, r12d
    lea edx, [rax + rdx * 2]
    kmovw k4, edx
    popcnt edx, edx
    vpermd zmm0, zmm23, zmm8
    vpbroadcastd zmm1, esi
    vpaddd zmm1, zmm1, zmm24
    vpcompressd zmm0{k4}{z}, zmm0
    vpcompressd zmm1{k4}{z}, zmm1
    vmovdqu32 [T + RAW_SRC + r10 * 4], zmm0
    vmovdqu32 [T + RAW_X + r10 * 4], zmm1
    add r10d, edx
    add esi, ecx
    jmp .batch
%%longer:
    NEXT_PAIR 12
    vmovdqa32 zmm13, zmm8
    vpermt2d zmm8, zmm25, zmm12
    vpermt2d zmm13, zmm26, zmm12
    vpcmpd k2, ymm15, [int_four]{1to8}, GT
    kortestb k2, k2
    jnz %%longest
    PUT_SAMPLES 8, 28, zmm27
    vpaddd zmm12, zmm28, [int_four]{1to16}
    PUT_SAMPLES 13, 12, zmm27
    add esi, ecx
    jmp .batch
%%longest:
    vmovdqa32 [T + SCRATCH + 640], zmm8
    vmovdqa32 [T + SCRATCH + 704], zmm13
    NEXT_PAIR 12
    vmovdqa32 [T + SCRATCH + 768], zmm12
    NEXT_PAIR 8
    vmovdqa32 zmm12, [T + SCRATCH + 768]
    vmovdqa32 zmm13, zmm12
    vpermt2d zmm12, zmm25, zmm8
    vpermt2d zmm13, zmm26, zmm8
    vmovdqu32 zmm0, [edge_eight]
    vmovdqu32 zmm1, [step_eight]
%assign half_i 0
%rep 2
%assign half_reg half_i + 12
    vmovdqa32 zmm8, [T + SCRATCH + 640 + half_i * 64]
    vshufi32x4 zmm2, zmm8, zmm%[half_reg], 0x44
    vshufi32x4 zmm2, zmm2, zmm2, 0xD8
    vshufi32x4 zmm3, zmm8, zmm%[half_reg], 0xEE
    vshufi32x4 zmm3, zmm3, zmm3, 0xD8
    PUT_SAMPLES 2, 0, zmm1
    vpaddd zmm0, zmm0, [int_two]{1to16}
    PUT_SAMPLES 3, 0, zmm1
    vpaddd zmm0, zmm0, [int_two]{1to16}
%assign half_i half_i + 1
%endrep
    add esi, ecx
%endmacro
%macro FIXED_STEPS 3
    vmulsd xmm%3, xmm%1, [fixed_scale]
    vbroadcastsd zmm4, xmm%3
    vcvtdq2pd zmm5, [iota]
    vmulpd zmm5, zmm4, zmm5
    vcvtdq2pd zmm6, [iota + 32]
    vmulpd zmm4, zmm4, zmm6
    vcvtpd2dq ymm5, zmm5
    vcvtpd2dq ymm4, zmm4
    vinserti64x4 zmm%2, zmm5, ymm4, 1
%endmacro
%define ALONG 16
%macro ALONG_EDGE 0
    vpbroadcastd zmm0, eax
    vpaddd zmm0, zmm0, zmm10
    vpbroadcastd zmm2, edx
    vpaddd zmm2, zmm2, zmm11
    vpaddd zmm4, zmm0, [int_four]{1to16}
    vpaddd zmm5, zmm2, [int_four]{1to16}
    vpandd zmm4, zmm4, [fixed_mask]{1to16}
    vpandd zmm5, zmm5, [fixed_mask]{1to16}
    vpminud zmm4, zmm4, zmm5
    mov eax, ALONG
    cmp ecx, eax
    cmovb eax, ecx
    mov edx, 0xFFFF
    bzhi edx, edx, eax
    kmovw k4, edx
    vpcmpud k1{k4}, zmm4, zmm29, 1
    kortestw k1, k1
    jnz .walk
    vpsrld zmm0, zmm0, FIXED_BITS
    vpsrld zmm2, zmm2, FIXED_BITS
    LOOK_UP 0, 2
    LOOK_DOWN 0
    vpbroadcastd zmm1, esi
    vmovdqu32 [T + RAW_SRC + r10 * 4], zmm0
    vmovdqu32 [T + RAW_X + r10 * 4], zmm1
%endmacro
%macro PAIR_BITS 0
    vmovdqu32 zmm0, [T + RAW_SRC + rcx * 4]
    vmovdqu32 zmm1, [T + RAW_SRC + rcx * 4 - 4]
    vptestmd k1, zmm0, zmm0
    vptestmd k1{k1}, zmm1, zmm1
    vpcmpd k1{k1}, zmm0, zmm1, NE
    kmovw eax, k1
%endmacro
%endif

mark_overhangs:
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    mov r14d, [raster_stride]
    mov ecx, [T + TC.npath]
.last_wall:
    dec ecx
    js .none
    cmp dword [T + PA_R + rcx * 4], ROLE_INNER
    ja .last_wall
    mov edx, [T + PA_S + rcx * 4]
    add edx, [T + PA_C + rcx * 4]
    PAD_POINTS
    mov ecx, [T + PA_S]
    vpbroadcastd W8, [int_max]
    vpbroadcastd W9, [int_min]
    vpbroadcastd W2, [stray_x]
    vpxor xmm0, xmm0, xmm0
.reach:
    vpaddd W3, W2, [r8 + rcx * 4]
    vpminsd W8, W8, [r9 + rcx * 4]
    vpmaxsd W9, W9, [r9 + rcx * 4]
    vpmaxud W0, W0, W3
    add ecx, WIDE / 4
    cmp ecx, edx
    jb .reach
    vpbroadcastd W3, [stray_y]
    vpaddd W1, W8, W3
    vpaddd W3, W9, W3
    vpmaxud W1, W1, W3
    STRAYS 0, 1
    jnz stray_overhangs
%ifdef AVX2
    vmovdqa ymm0, ymm8
    vmovdqa ymm1, ymm9
%else
    vextracti64x4 ymm0, zmm8, 1
    vextracti64x4 ymm1, zmm9, 1
    vpminsd ymm0, ymm0, ymm8
    vpmaxsd ymm1, ymm1, ymm9
%endif
    vextracti128 xmm2, ymm0, 1
    vpminsd xmm0, xmm0, xmm2
    vpshufd xmm2, xmm0, 0x4E
    vpminsd xmm0, xmm0, xmm2
    vpshufd xmm2, xmm0, 0xB1
    vpminsd xmm0, xmm0, xmm2
    vextracti128 xmm2, ymm1, 1
    vpmaxsd xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0x4E
    vpmaxsd xmm1, xmm1, xmm2
    vpshufd xmm2, xmm1, 0xB1
    vpmaxsd xmm1, xmm1, xmm2
    vpunpckldq xmm0, xmm0, xmm1
    vcvtdq2pd xmm0, xmm0
    vmovddup xmm1, [cell_inv]
    vmulpd xmm0, xmm0, xmm1
    vcvttpd2dq xmm0, xmm0
    vmovd r10d, xmm0
    vpextrd ecx, xmm0, 1
    sub r10d, [raster_y]
    sub ecx, [raster_y]
    xor eax, eax
    dec r10d
    cmovs r10d, eax
    add ecx, 2
    imul r10d, r14d
    imul ecx, r14d
    and r10d, -NEED_BLOCK
    imul eax, [T + TC.layer], LAYER_BYTES
    add rax, [layers]
    mov rax, [rax + LAYER.raster - LAYER_BYTES]
    lea rdi, [T + WALL_TILES]
    mov edx, r10d
    lea rsi, [rax + r14]
.tiles:
%ifdef AVX2
    vmovdqu ymm0, [rax + rdx]
    vpor ymm0, ymm0, [rsi + rdx]
    vmovdqu ymm1, [rax + rdx + 8]
    vpor ymm1, ymm1, [rsi + rdx + 8]
    vpsrlq ymm2, ymm0, 1
    vpsllq ymm1, ymm1, 63
    vpor ymm0, ymm0, ymm2
    vpor ymm0, ymm0, ymm1
    vmovdqa [rdi + rdx], ymm0
%else
    vmovdqu64 zmm0, [rax + rdx]
    vporq zmm0, zmm0, [rsi + rdx]
    vmovdqu64 zmm1, [rax + rdx + 8]
    vporq zmm1, zmm1, [rsi + rdx + 8]
    vpshrdq zmm1, zmm0, zmm1, 1
    vporq zmm0, zmm0, zmm1
    vmovdqa64 [rdi + rdx], zmm0
%endif
    add edx, NEED_BLOCK
    cmp edx, ecx
    jb .tiles
    WALL_CONSTANTS
    mov r12d, 0x5555
    xor ebx, ebx
.path:
    cmp ebx, [T + TC.npath]
    jae .none
    mov eax, [T + PA_R + rbx * 4]
    inc ebx
    cmp eax, ROLE_INNER
    ja .path
    cmp dword [T + PA_W + rbx * 4 - 4], 0
    je .thin
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + PA_C + rbx * 4 - 4]
    lea ebp, [rbp + rsi - 1]
    xor r13d, r13d
    xor r10d, r10d
    xor r11d, r11d
.batch:
    cmp r10d, SLOTS - 64
    ja too_complex
    SHORT_EDGES
    jmp .batch
.long:
    vsqrtsd xmm5, xmm4, xmm4
    vcvttsd2si ecx, xmm5
    inc ecx
    lea eax, [rcx + r10]
    cmp eax, SLOTS - 64
    ja too_complex
    inc esi
    vmovsd [T + SCRATCH + 560], xmm1
    vmovsd [T + SCRATCH + 568], xmm3
    vcvtsi2sd xmm5, xmm5, ecx
    vdivsd xmm1, xmm1, xmm5
    vdivsd xmm3, xmm3, xmm5
    vmulsd xmm8, xmm1, [half]
    vmulsd xmm9, xmm3, [half]
    vmovapd xmm12, xmm0
    vmovapd xmm13, xmm2
    vaddsd xmm6, xmm12, xmm8
    vaddsd xmm7, xmm13, xmm9
    push r10
    push rcx
    push r11
    push r12
    vmovsd xmm5, [edge_slack]
    vaddsd xmm0, xmm12, [T + SCRATCH + 560]
    vaddsd xmm2, xmm13, [T + SCRATCH + 568]
    vminsd xmm14, xmm12, xmm0
    vmaxsd xmm15, xmm12, xmm0
    vsubsd xmm14, xmm14, xmm5
    vaddsd xmm15, xmm15, xmm5
    vcvttsd2si eax, xmm14
    vcvttsd2si edx, xmm15
    cmp eax, edx
    je .upright
    vminsd xmm14, xmm13, xmm2
    vmaxsd xmm15, xmm13, xmm2
    vsubsd xmm14, xmm14, xmm5
    vaddsd xmm15, xmm15, xmm5
    vcvttsd2si eax, xmm14
    vcvttsd2si edx, xmm15
    cmp eax, edx
    jne .crooked
    sub eax, [raster_y]
    imul eax, r14d
    lea r11, [rdi + rax]
    vsubsd xmm0, xmm0, xmm8
    vsubsd xmm14, xmm0, xmm5
    vaddsd xmm15, xmm0, xmm5
    vcvttsd2si eax, xmm14
    vcvttsd2si edx, xmm15
    cmp eax, edx
    jne .crooked
    vcvttsd2si edx, xmm6
    cmp eax, edx
    jle .rightward
    xchg eax, edx
.rightward:
    sub eax, [raster_x]
    sub edx, [raster_x]
    mov r10, -1
    shlx r10, r10, rax
    not edx
    mov r12, -1
    shrx r12, r12, rdx
    not edx
    shr eax, 6
    shr edx, 6
    cmp eax, edx
    je .one_word
    mov rcx, [r11 + rax * 8]
    and rcx, r10
    cmp rcx, r10
    jne .crooked
.words:
    inc eax
    cmp eax, edx
    jae .last_word
    cmp qword [r11 + rax * 8], -1
    je .words
    jmp .crooked
.one_word:
    and r12, r10
.last_word:
    mov rcx, [r11 + rdx * 8]
    and rcx, r12
    cmp rcx, r12
    jne .crooked
    jmp .carried
.upright:
    sub eax, [raster_x]
    mov r12d, eax
    shr eax, 6
    lea r11, [rdi + rax * 8]
    vsubsd xmm2, xmm2, xmm9
    vsubsd xmm14, xmm2, xmm5
    vaddsd xmm15, xmm2, xmm5
    vcvttsd2si eax, xmm14
    vcvttsd2si edx, xmm15
    cmp eax, edx
    jne .crooked
    vcvttsd2si edx, xmm7
    cmp eax, edx
    jle .upward
    xchg eax, edx
.upward:
    sub edx, eax
    sub eax, [raster_y]
    imul eax, r14d
    add r11, rax
    mov r10, -1
.rows:
    and r10, [r11]
    add r11, r14
    dec edx
    jns .rows
    bt r10, r12
    jnc .crooked
.carried:
    pop r12
    pop r11
    pop rcx
    pop r10
    or r13d, 1
    vmovd xmm1, esi
    vpbroadcastd ymm1, xmm1
    vpxor xmm0, xmm0, xmm0
.carry:
    vmovdqu [T + RAW_SRC + r10 * 4], ymm0
    vmovdqu [T + RAW_X + r10 * 4], ymm1
    add r10d, 8
    sub ecx, 8
    ja .carry
    add r10d, ecx
    jmp .again
.crooked:
    mov r11, [rsp + 8]
    mov rcx, [rsp + 16]
    mov r10, [rsp + 24]
    vmovapd xmm14, xmm1
    vmovapd xmm15, xmm3
    vmovsd [T + SCRATCH + 512], xmm1
    vmovsd [T + SCRATCH + 520], xmm3
    vmovsd [T + SCRATCH + 528], xmm8
    vmovsd [T + SCRATCH + 536], xmm9
    vmovsd [T + SCRATCH + 544], xmm12
    vmovsd [T + SCRATCH + 552], xmm13
    vxorpd xmm5, xmm5, xmm5
    vucomisd xmm14, xmm5
    jne .sloped_x
    vroundsd xmm6, xmm6, xmm6, 11
    vaddsd xmm6, xmm6, [half]
.sloped_x:
    vucomisd xmm15, xmm5
    jne .sloped_y
    vroundsd xmm7, xmm7, xmm7, 11
    vaddsd xmm7, xmm7, [half]
.sloped_y:
    vmulsd xmm12, xmm6, [fixed_scale]
    vmulsd xmm13, xmm7, [fixed_scale]
    FIXED_STEPS 14, 10, 8
    FIXED_STEPS 15, 11, 9
    xor r12d, r12d
.along:
    vcvtsi2sd xmm6, xmm6, r12d
    vmovapd xmm7, xmm6
    vfmadd213sd xmm6, xmm8, xmm12
    vfmadd213sd xmm7, xmm9, xmm13
    vcvtsd2si eax, xmm6
    vcvtsd2si edx, xmm7
    ALONG_EDGE
    add r12d, ALONG
    add r10d, ALONG
    sub ecx, ALONG
    ja .along
    add r10d, ecx
    pop r12
    add rsp, 24
    jmp .again
.walk:
    pop r12
    pop r11
    pop rcx
    pop r10
    vmovsd xmm0, [T + SCRATCH + 544]
    vmovsd xmm2, [T + SCRATCH + 552]
.step:
    vaddsd xmm4, xmm0, [T + SCRATCH + 528]
    vaddsd xmm5, xmm2, [T + SCRATCH + 536]
    vcvttsd2si eax, xmm4
    vcvttsd2si edx, xmm5
    sub eax, [raster_x]
    sub edx, [raster_y]
    imul edx, r14d
    lea eax, [rax + rdx * 8]
    vaddsd xmm0, xmm0, [T + SCRATCH + 512]
    vaddsd xmm2, xmm2, [T + SCRATCH + 520]
    xor edx, edx
    bt [rdi], eax
    cmovc eax, edx
    adc r13d, 0
    or r11d, eax
    mov [T + RAW_SRC + r10 * 4], eax
    mov [T + RAW_X + r10 * 4], esi
    inc r10d
    dec ecx
    jnz .step
.again:
%ifdef AVX2
    vbroadcastsd ymm8, [cell_inv]
    vbroadcastsd ymm9, [half]
%endif
    jmp .batch
.sampled:
    test r11d, r11d
    jz .path
    test r13d, r13d
    jne .supported
    cmp dword [supports], 0
    jne .supported
    cmp dword [T + PA_R + rbx * 4 - 4], ROLE_OUTER
    jne .supported
    mov dword [floating], 1
.supported:
    mov eax, [T + RAW_SRC + r10 * 4 - 4]
    mov [T + RAW_SRC - 4], eax
    mov dword [T + RAW_X + r10 * 4], -1
    xor ecx, ecx
    xor edx, edx
    lea rsi, [T + WALL_BITS + 64]
    mov qword [rsi - 8], 0
.pairs:
    PAIR_BITS
%ifdef AVX2
    mov [rsi + rdx], al
    inc edx
%else
    mov [rsi + rdx], ax
    add edx, 2
%endif
    add ecx, NEED_BLOCK / 4
    cmp ecx, r10d
    jb .pairs
    mov qword [rsi + rdx], 0
    mov qword [rsi + rdx + 8], 0
    mov qword [rsi + rdx + 16], 0
    mov eax, r10d
    shr eax, 6
    mov ecx, r10d
    and ecx, 63
    mov rdx, -1
    bzhi rcx, rdx, rcx
    and [rsi + rax * 8], rcx
    lea ecx, [r10 + 14]
    shr ecx, 6
.grow:
    mov rax, [rsi + rcx * 8]
    mov rdx, [rsi + rcx * 8 - 8]
%assign span 1
%rep 3
    mov rbp, rax
    shld rbp, rdx, span
    or rax, rbp
    mov rbp, rdx
    shl rbp, span
    or rdx, rbp
%assign span span * 2
%endrep
    mov rbp, rax
    shld rbp, rdx, 4
    or rax, rbp
    mov [rsi + rcx * 8], rax
    dec ecx
    jns .grow
    mov eax, [rsi]
    and eax, 63
    mov ecx, r10d
    shr ecx, 6
    xor edx, edx
    mov rbp, rax
    mov r11, rax
    push rcx
    mov ecx, r10d
    shl rbp, cl
    neg ecx
    shr r11, cl
    test r10d, 63
    cmovz r11, rdx
    pop rcx
    or [rsi + rcx * 8], rbp
    or [rsi + rcx * 8 + 8], r11
    lea ecx, [r10 + 6]
    mov eax, ecx
    shr eax, 3
    movzx eax, word [rsi + rax]
    and ecx, 7
    shr eax, cl
    movzx eax, al
    shl eax, 6
    or [rsi], rax

    mov eax, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + TC.npoint]
    mov ecx, [r8 + rax * 4]
    mov [r8 + rbp * 4], ecx
    mov ecx, [r9 + rax * 4]
    mov [r9 + rbp * 4], ecx
    inc eax
    mov [T + SCRATCH + 560], ebp
    xor r11d, r11d
.run:
    lea ecx, [r11 + 6]
    mov edx, ecx
    shr edx, 6
    mov r13, [rsi + rdx * 8]
    xor edi, edi
    bt r13, rcx
    sbb rdi, rdi
    mov r12d, [T + PA_R + rbx * 4 - 4]
    push rcx
    mov ecx, ROLE_OVERHANG
    test edi, edi
    cmovnz r12d, ecx
    pop rcx
    xor r13, rdi
    push rcx
    and ecx, 63
    shr r13, cl
    shl r13, cl
    pop rcx
.seek:
    test r13, r13
    jnz .sought
    inc edx
    mov ecx, edx
    shl ecx, 6
    lea ecx, [rcx - 6]
    cmp ecx, r10d
    jae .to_end
    mov r13, [rsi + rdx * 8]
    xor r13, rdi
    jmp .seek
.sought:
    tzcnt r13, r13
    mov ecx, edx
    shl ecx, 6
    lea ecx, [rcx + r13 - 6]
    cmp ecx, r10d
    jb .ends
.to_end:
    mov ecx, r10d
.ends:
    mov edx, [T + RAW_X + rcx * 4 - 4]
    mov edi, edx
    sub edi, eax
    lea r13d, [rbp + rdi]
    cmp r13d, POINTS - PATHS - 128
    jae too_complex
    push rcx
    push rsi
    lea rcx, [T + PV_ROLE]
    add rcx, rbp
    vmovd xmm0, r12d
    vpbroadcastb ymm0, xmm0
    xor esi, esi
.roles:
    vmovdqu [rcx + rsi], ymm0
    add esi, 32
    cmp esi, edi
    jbe .roles
    lea rcx, [r8 + rax * 4]
    lea rax, [r9 + rax * 4]
    lea r13, [r8 + rbp * 4 + 4]
    lea r12, [r9 + rbp * 4 + 4]
    xor esi, esi
    test edi, edi
    jz .copied
.vertices:
    vmovdqu ymm0, [rcx + rsi * 4]
    vmovdqu ymm1, [rax + rsi * 4]
    vmovdqu [r13 + rsi * 4], ymm0
    vmovdqu [r12 + rsi * 4], ymm1
    add esi, 8
    cmp esi, edi
    jb .vertices
.copied:
    pop rsi
    pop rcx
    lea ebp, [rbp + rdi + 1]
    mov eax, edx
    cmp [T + RAW_X + rcx * 4], edx
    je .between
    vmovd xmm0, [r8 + rdx * 4]
    vpinsrd xmm0, xmm0, [r9 + rdx * 4], 1
    inc eax
    jmp .point
.between:
    mov edi, ecx
.before:
    dec edi
    jz .first
    cmp [T + RAW_X + rdi * 4 - 4], edx
    je .before
.first:
    mov r12d, ecx
.after:
    inc r12d
    cmp [T + RAW_X + r12 * 4], edx
    je .after
    sub r12d, edi
    vcvtsi2sd xmm0, xmm0, r12d
    vmovddup xmm0, xmm0
    LOADPT xmm1, r8, r9, rdx
    dec edx
    LOADPT xmm2, r8, r9, rdx
    vsubpd xmm3, xmm1, xmm2
    vdivpd xmm3, xmm3, xmm0
    mov edx, ecx
    sub edx, edi
    vcvtsi2sd xmm0, xmm0, edx
    vmovddup xmm0, xmm0
    vfmadd213pd xmm0, xmm3, xmm2
    vcvtpd2dq xmm0, xmm0
.point:
    vmovd [r8 + rbp * 4], xmm0
    vpextrd [r9 + rbp * 4], xmm0, 1
    mov r11d, ecx
    cmp ecx, r10d
    jb .run
    mov r11d, [T + SCRATCH + 560]
    inc ebp
    mov [T + TC.npoint], ebp
    sub ebp, r11d
    mov [T + PA_S + rbx * 4 - 4], r11d
    mov [T + PA_C + rbx * 4 - 4], ebp
    mov byte [T + PA_SPLIT + rbx - 1], 1
    lea rdi, [T + WALL_TILES]
    mov r12d, 0x5555
    jmp .path
.thin:
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + PA_C + rbx * 4 - 4]
    cmp ebp, 2
    jne .path
    lea ebp, [rsi + rbp - 1]
    vmovss xmm0, [T + PV_W + rsi * 4]
    vminss xmm0, xmm0, [T + PV_W + rbp * 4]
    vcvtss2sd xmm0, xmm0, xmm0
    vucomisd xmm0, [width_outer]
    jb .path
    vmovddup xmm6, [cell_inv]
    vmovddup xmm7, [raster_x]
    lea eax, [r14 * 8]
    shl eax, 16
    inc eax
    vmovd xmm8, eax
    vpbroadcastd xmm8, xmm8
    LOADPT xmm0, r8, r9, rsi
    LOADPT xmm1, r8, r9, rbp
    vmulpd xmm0, xmm0, xmm6
    vmulpd xmm1, xmm1, xmm6
    vcvttpd2dq xmm0, xmm0
    vcvttpd2dq xmm1, xmm1
    vpunpcklqdq xmm0, xmm0, xmm1
    vpsubd xmm0, xmm0, xmm7
    vpackssdw xmm0, xmm0, xmm0
    vpmaddwd xmm0, xmm0, xmm8
    vmovd edx, xmm0
    vpextrd ecx, xmm0, 1
    lea rdi, [T + WALL_TILES]
%macro ANCHORED 2
    lea eax, [%1 - 1]
    mov r10d, eax
    shr r10d, 3
    and eax, 7
    lea r11, [rdi + r10]
    sub r11, r14
    movzx r10d, word [r11]
    movzx r11d, word [r11 + r14 * 2]
    or r10d, r11d
    shrx r10d, r10d, eax
    test r10d, 7
    setnz %2
%endmacro
    ANCHORED rdx, r13b
    ANCHORED rcx, dl
    mov al, r13b
    cmp al, dl
    je .reset_wall
    add dl, 2
    mov [T + PA_SPLIT + rbx - 1], dl
.reset_wall:
    WALL_CONSTANTS
    mov r12d, 0x5555
    jmp .path
.none:
    ret

stray_overhangs:
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    vmovddup xmm6, [cell_inv]
    vmovq xmm7, [raster_x]
    mov r14d, [raster_stride]
    lea r12d, [r14 * 8]
    imul eax, [T + TC.layer], LAYER_BYTES
    add rax, [layers]
    mov rax, [rax + LAYER.raster - LAYER_BYTES]
    lea rdi, [T + WALL_TILES]
    mov ecx, [raster_size]
    sub ecx, r14d
    sub ecx, 8
    and ecx, -NEED_BLOCK
    xor edx, edx
    lea rsi, [rax + r14]
.tiles:
%ifdef AVX2
    vmovdqu ymm0, [rax + rdx]
    vpor ymm0, ymm0, [rsi + rdx]
    vmovdqu ymm1, [rax + rdx + 8]
    vpor ymm1, ymm1, [rsi + rdx + 8]
    vpsrlq ymm2, ymm0, 1
    vpsllq ymm1, ymm1, 63
    vpor ymm0, ymm0, ymm2
    vpor ymm0, ymm0, ymm1
    vmovdqa [rdi + rdx], ymm0
%else
    vmovdqu64 zmm0, [rax + rdx]
    vporq zmm0, zmm0, [rsi + rdx]
    vmovdqu64 zmm1, [rax + rdx + 8]
    vporq zmm1, zmm1, [rsi + rdx + 8]
    vpsrlq zmm2, zmm0, 1
    vpsllq zmm1, zmm1, 63
    vpternlogq zmm0, zmm1, zmm2, 0xfe
    vmovdqa64 [rdi + rdx], zmm0
%endif
    add edx, NEED_BLOCK
    cmp edx, ecx
    jb .tiles
    vmovd xmm8, r12d
    vpslld xmm8, xmm8, 16
    vpinsrw xmm8, xmm8, [int_one], 0
    vpbroadcastd xmm8, xmm8
    vpunpcklqdq xmm7, xmm7, xmm7
    vmovddup xmm9, [half]
    xor r12d, r12d
    xor ebx, ebx
.path:
    cmp ebx, [T + TC.npath]
    jae .done
    mov eax, [T + PA_R + rbx * 4]
    inc ebx
    cmp eax, ROLE_INNER
    ja .path
.wall:
    cmp dword [T + PA_W + rbx * 4 - 4], 0
    je .thin
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + PA_C + rbx * 4 - 4]
    add ebp, esi
    lea rdi, [T + WALL_TILES]
    xor r13d, r13d
    xor r10d, r10d
    xor r11d, r11d
    LOADPT xmm0, r8, r9, rsi
    vmulpd xmm0, xmm0, xmm6
.sample_edge:
    inc esi
    LOADPT xmm1, r8, r9, rsi
    vmulpd xmm1, xmm1, xmm6
    vsubpd xmm2, xmm1, xmm0
    vmulpd xmm3, xmm2, xmm2
    vunpckhpd xmm4, xmm3, xmm3
    vaddsd xmm3, xmm3, xmm4
    vucomisd xmm3, [one]
    mov ecx, 1
    jb .single
    vucomisd xmm3, [four]
    mov ecx, 2
    jb .double
    vsqrtsd xmm3, xmm3, xmm3
    vcvttsd2si ecx, xmm3
    inc ecx
    vcvtsi2sd xmm3, xmm3, ecx
    vmovddup xmm3, xmm3
    vdivpd xmm2, xmm2, xmm3
    jmp .single
.double:
    vmulpd xmm2, xmm2, xmm9
.single:
    lea eax, [rcx + r10]
    cmp eax, SLOTS - 32
    ja too_complex
    mov [T + RAW_X + rsi * 4], eax
    vmulpd xmm4, xmm2, xmm9
    test ecx, 1
    jz .pairs
    vaddpd xmm3, xmm0, xmm4
    vcvttpd2dq xmm3, xmm3
    vpsubd xmm3, xmm3, xmm7
    vpackssdw xmm3, xmm3, xmm3
    vpmaddwd xmm3, xmm3, xmm8
    vmovd edx, xmm3
    vaddpd xmm0, xmm0, xmm2
%macro WALL_SAMPLE 1
    mov eax, edx
    shr eax, 6
    mov rax, [rdi + rax * 8]
    bt rax, rdx
    cmovc edx, r12d
    adc r13d, 0
    or r11d, edx
    mov [T + RAW_SRC + r10 * 4 + %1], edx
%endmacro
    WALL_SAMPLE 0
    inc r10d
    dec ecx
    jz .sample_done
.pairs:
    vinsertf128 ymm4, ymm4, xmm4, 1
.sample:
    vaddpd xmm5, xmm0, xmm2
    vinsertf128 ymm3, ymm0, xmm5, 1
    vaddpd ymm3, ymm3, ymm4
    vcvttpd2dq xmm3, ymm3
    vpsubd xmm3, xmm3, xmm7
    vpackssdw xmm3, xmm3, xmm3
    vpmaddwd xmm3, xmm3, xmm8
    vaddpd xmm0, xmm5, xmm2
    vmovd edx, xmm3
    WALL_SAMPLE 0
    vpextrd edx, xmm3, 1
    WALL_SAMPLE 4
    add r10d, 2
    sub ecx, 2
    jnz .sample
.sample_done:
    vmovapd xmm0, xmm1
    lea eax, [rsi + 1]
    cmp eax, ebp
    jb .sample_edge
    test r11d, r11d
    jz .path
    test r13d, r13d
    jne .supported
    cmp dword [supports], 0
    jne .supported
    cmp dword [T + PA_R + rbx * 4 - 4], ROLE_OUTER
    jne .supported
    mov dword [floating], 1
.supported:
    lea r13, [T + FLAG + 16]
    push rdi
    lea rdi, [r13 - 16]
    lea ecx, [r10 + 32]
    xor eax, eax
    rep stosb
    pop rdi
    xor ecx, ecx
    mov edx, [T + RAW_SRC + r10 * 4 - 4]
    mov [T + RAW_SRC - 4], edx
    vpxor xmm0, xmm0, xmm0
.pair:
%ifdef AVX2
    vmovdqu ymm1, [T + RAW_SRC + rcx * 4 - 4]
    vmovdqu ymm2, [T + RAW_SRC + rcx * 4]
    vpcmpeqd ymm3, ymm1, ymm2
    vpcmpeqd ymm1, ymm1, ymm0
    vpcmpeqd ymm2, ymm2, ymm0
    vpor ymm1, ymm1, ymm2
    vpor ymm1, ymm1, ymm3
    vmovmskps eax, ymm1
    xor eax, 255
%else
    vmovdqu32 zmm1, [T + RAW_SRC + rcx * 4 - 4]
    vmovdqu32 zmm2, [T + RAW_SRC + rcx * 4]
    vptestmd k1, zmm1, zmm1
    vptestmd k2, zmm2, zmm2
    vpcmpd k3{k1}, zmm1, zmm2, 4
    kandw k2, k2, k3
    kmovw eax, k2
%endif
    mov edx, r10d
    sub edx, ecx
    cmp edx, 16
    jae .full
    bzhi eax, eax, edx
.full:
    test eax, eax
    jz .next_pair
.mark:
    tzcnt edx, eax
    add edx, ecx
    mov qword [r13 + rdx - 6], -1
    mov dword [r13 + rdx + 2], -1
    blsr eax, eax
    jnz .mark
.next_pair:
%ifdef AVX2
    add ecx, 8
%else
    add ecx, 16
%endif
    cmp ecx, r10d
    jb .pair
    mov rax, [r13 - 8]
    or [r13 + r10 - 8], rax
    mov rax, [r13 + r10]
    or [r13], rax
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + TC.npoint]
    mov r11d, ebp
    xor ecx, ecx
    mov eax, [r8 + rsi * 4]
    mov [r8 + rbp * 4], eax
    mov eax, [r9 + rsi * 4]
    mov [r9 + rbp * 4], eax
.group:
    inc esi
    mov edx, [T + RAW_X + rsi * 4]
    mov edi, ecx
.part:
    vmovdqu ymm0, [r13 + rcx]
    vpmovmskb eax, ymm0
    mov r12d, eax
    add eax, eax
    xor eax, r12d
    and eax, -2
    tzcnt eax, eax
    add ecx, eax
    cmp ecx, edx
    jae .vertex
    cmp eax, 32
    jne .split
    dec ecx
    jmp .part
.split:
    mov eax, edx
    sub eax, edi
    vcvtsi2sd xmm0, xmm0, eax
    vmovddup xmm0, xmm0
    LOADPT xmm1, r8, r9, rsi
    dec esi
    LOADPT xmm2, r8, r9, rsi
    inc esi
    vsubpd xmm3, xmm1, xmm2
    vdivpd xmm3, xmm3, xmm0
    mov eax, ecx
    sub eax, edi
    vcvtsi2sd xmm0, xmm0, eax
    vmovddup xmm0, xmm0
    vfmadd213pd xmm0, xmm3, xmm2
    vcvtpd2dq xmm0, xmm0
    jmp .store
.vertex:
    mov ecx, edx
    vmovd xmm0, [r8 + rsi * 4]
    vpinsrd xmm0, xmm0, [r9 + rsi * 4], 1
.store:
    mov eax, [T + PA_R + rbx * 4 - 4]
    cmp byte [r13 + rcx - 1], 0
    je .regular
    mov eax, ROLE_OVERHANG
.regular:
    mov [T + PV_ROLE + rbp], al
    inc ebp
    cmp ebp, POINTS - PATHS
    jae too_complex
    vmovd [r8 + rbp * 4], xmm0
    vpextrd [r9 + rbp * 4], xmm0, 1
    cmp ecx, edx
    jb .part
    cmp ecx, r10d
    jb .group
    inc ebp
    mov [T + TC.npoint], ebp
    sub ebp, r11d
    mov [T + PA_S + rbx * 4 - 4], r11d
    mov [T + PA_C + rbx * 4 - 4], ebp
    xor r12d, r12d
    mov byte [T + PA_SPLIT + rbx - 1], 1
    jmp .path
.thin:
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + PA_C + rbx * 4 - 4]
    cmp ebp, 2
    jne .path
    lea ebp, [rsi + rbp - 1]
    vmovss xmm0, [T + PV_W + rsi * 4]
    vminss xmm0, xmm0, [T + PV_W + rbp * 4]
    vcvtss2sd xmm0, xmm0, xmm0
    vucomisd xmm0, [width_outer]
    jb .path
    LOADPT xmm0, r8, r9, rsi
    LOADPT xmm1, r8, r9, rbp
    vmulpd xmm0, xmm0, xmm6
    vmulpd xmm1, xmm1, xmm6
    vcvttpd2dq xmm0, xmm0
    vcvttpd2dq xmm1, xmm1
    vpunpcklqdq xmm0, xmm0, xmm1
    vpsubd xmm0, xmm0, xmm7
    vpackssdw xmm0, xmm0, xmm0
    vpmaddwd xmm0, xmm0, xmm8
    vmovd edx, xmm0
    vpextrd ecx, xmm0, 1
    lea rdi, [T + WALL_TILES]
    ANCHORED rdx, r13b
    ANCHORED rcx, dl
    mov al, r13b
    cmp al, dl
    je .path
    add dl, 2
    mov [T + PA_SPLIT + rbx - 1], dl
    jmp .path
.done:
    ret
