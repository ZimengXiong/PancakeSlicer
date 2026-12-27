%define OUT rdi

%ifdef AVX2
%macro TEXT 1
    vmovdqu ymm0, [%1]
    vmovdqu [OUT], ymm0
    vmovdqu ymm0, [%1 + 32]
    vmovdqu [OUT + 32], ymm0
    add OUT, %1_len
%endmacro
%include "src-avx2/digits.inc"
%else
%macro TEXT 1
    vmovdqu8 zmm0, [%1]
    vmovdqu8 [OUT], zmm0
    add OUT, %1_len
%endmacro

%macro FMT_DIGITS 0
    vpxord xmm1, xmm1, xmm1
    vpmadd52huq zmm1, zmm0, zmm17
    vpmadd52luq zmm0, zmm1, zmm18
    vpmulhuw zmm1, zmm0, zmm19
    vpsrlw zmm1, zmm1, 3
    vpmulld zmm1, zmm1, zmm20
    vpaddd zmm0, zmm0, zmm1
    vpmulhuw zmm1, zmm0, zmm21
    vpmullw zmm1, zmm1, zmm22
    vpaddw zmm0, zmm0, zmm1
    vpord zmm0, zmm0, zmm23
%endmacro
%endif

put_uint:
    cmp eax, 100000000
    jae .large
    mov edx, eax
    mov esi, 0xD1B71759
    imul rdx, rsi
    shr rdx, 45
    imul esi, edx, 10000
    sub eax, esi
    shl rax, 32
    or rax, rdx
    imul rdx, rax, 10486
    shr rdx, 20
    mov r8, 0x7F0000007F
    and rdx, r8
    imul rsi, rdx, 100
    sub rax, rsi
    shl rax, 16
    or rax, rdx
    imul rdx, rax, 103
    shr rdx, 10
    mov r8, 0x000F000F000F000F
    and rdx, r8
    lea rsi, [rdx + rdx * 4]
    add rsi, rsi
    sub rax, rsi
    shl rax, 8
    or rax, rdx
    mov rdx, 1 << 56
    or rdx, rax
    tzcnt rdx, rdx
    and edx, 56
    mov rsi, 0x3030303030303030
    or rax, rsi
    shrx rax, rax, rdx
    mov [OUT], rax
    shr edx, 3
    sub rdx, 8
    sub OUT, rdx
    ret
.large:
    lea rsi, [T + SCRATCH + 1024]
    mov r8d, 10
.digit:
    xor edx, edx
    div r8d
    add edx, '0'
    dec rsi
    mov [rsi], dl
    test eax, eax
    jnz .digit
    lea rdx, [T + SCRATCH + 1024]
    sub rdx, rsi
    vmovdqu xmm0, [rsi]
    vmovdqu [OUT], xmm0
    add OUT, rdx
    ret

put_fixed:
    mov ecx, eax
    imul rcx, rcx, 0x10624DD3
    shr rcx, 38
    imul edx, ecx, 1000
    sub eax, edx
    push rax
    mov eax, ecx
    call put_uint
    pop rax
    test eax, eax
    jz .done
    imul ecx, eax, 41
    shr ecx, 12
    imul edx, ecx, 100
    sub eax, edx
    imul edx, eax, 103
    shr edx, 10
    lea esi, [rdx + rdx * 4]
    add esi, esi
    sub eax, esi
    shl ecx, 8
    shl edx, 16
    shl eax, 24
    or ecx, edx
    or ecx, eax
    lzcnt eax, ecx
    or ecx, 0x3030302E
    mov [OUT], ecx
    shr eax, 3
    sub rax, 4
    sub OUT, rax
.done:
    ret

%ifndef AVX2
emit_constants:
    vpbroadcastq zmm17, [c_div1e4]
    vpbroadcastq zmm18, [c_mul1e4]
    vpbroadcastd zmm19, [c_div100]
    vpbroadcastd zmm20, [c_mul100]
    vpbroadcastd zmm21, [c_div10]
    vpbroadcastd zmm22, [c_mul10]
    vpbroadcastd zmm23, [c_ascii]
    vmovdqa64 zmm24, [c_glyph]
    vmovdqa64 zmm25, [fmt_order0]
    vmovdqa64 zmm26, [fmt_order1]
    vmovdqa64 zmm27, [fmt_travel]
    vmovdqa32 zmm28, [fmt_thresh2]
    vmovdqa32 zmm29, [fmt_shuf_pair]
    ret
%endif

nn_build:
    mov r8d, [T + TC.nn_n]
    add r8d, 15
    and r8d, -16
    mov [T + TC.nn_first], r8d
    lea r9, [T + PA_R]
    lea r10, [T + PA_S]
    lea r11, [T + PA_C]
    lea rbx, [T + PV_X]
    lea rbp, [T + PV_Y]
    xor ecx, ecx
.path:
    cmp ecx, [T + TC.npath]
    jae .done
    mov edx, [r9 + rcx * 4]
    bt eax, edx
    jnc .next
    mov edx, [r10 + rcx * 4]
    mov esi, [r11 + rcx * 4]
    add esi, edx
    dec esi
    vcvtsi2ss xmm0, FP_SRC, dword [rbx + rdx * 4]
    vcvtsi2ss xmm1, FP_SRC, dword [rbp + rdx * 4]
    vcvtsi2ss xmm2, FP_SRC, dword [rbx + rsi * 4]
    vcvtsi2ss xmm3, FP_SRC, dword [rbp + rsi * 4]
    lea rdi, [T + NN_X0]
    vmovss [rdi + r8 * 4], xmm0
    lea rdi, [T + NN_Y0]
    vmovss [rdi + r8 * 4], xmm1
    lea rdi, [T + NN_X1]
    vmovss [rdi + r8 * 4], xmm2
    lea rdi, [T + NN_Y1]
    vmovss [rdi + r8 * 4], xmm3
    lea rdi, [T + NN_ID]
    mov [rdi + r8 * 4], ecx
    inc r8d
.next:
    inc ecx
    jmp .path
.done:
    mov [T + TC.nn_n], r8d
    mov eax, r8d
    sub eax, [T + TC.nn_first]
    lea rdi, [T + NN_X0]
    lea rsi, [T + NN_X1]
    mov ecx, 16
    vbroadcastss xmm0, [far_away]
.pad:
    vmovss [rdi + r8 * 4], xmm0
    vmovss [rsi + r8 * 4], xmm0
    inc r8d
    dec ecx
    jnz .pad
    ret

nn_find:
    lea r8, [T + NN_X0]
    lea r9, [T + NN_Y0]
    lea r10, [T + NN_X1]
    lea r11, [T + NN_Y1]
    vcvtsi2ss xmm0, FP_SRC, dword [T + TC.posx]
    vcvtsi2ss xmm1, FP_SRC, dword [T + TC.posy]
%ifdef AVX2
%include "src-avx2/paths.inc"
%else
    vbroadcastss zmm0, xmm0
    vbroadcastss zmm1, xmm1
    vbroadcastss zmm2, [plus_inf]
    vpternlogd zmm3, zmm3, zmm3, 0xFF
    vpbroadcastd zmm4, eax
    vpaddd zmm4, zmm4, [iota]
    vpbroadcastd zmm5, [int_sixteen]
.scan:
    vsubps zmm6, zmm0, [r8 + rax * 4]
    vsubps zmm7, zmm1, [r9 + rax * 4]
    vmulps zmm6, zmm6, zmm6
    vfmadd231ps zmm6, zmm7, zmm7
    vsubps zmm8, zmm0, [r10 + rax * 4]
    vsubps zmm9, zmm1, [r11 + rax * 4]
    vmulps zmm8, zmm8, zmm8
    vfmadd231ps zmm8, zmm9, zmm9
    vminps zmm6, zmm6, zmm8
    vcmpps k1, zmm6, zmm2, 1
    vmovaps zmm2{k1}, zmm6
    vmovdqa32 zmm3{k1}, zmm4
    vpaddd zmm4, zmm4, zmm5
    add eax, 16
    cmp eax, edx
    jb .scan
    vextractf64x4 ymm6, zmm2, 1
    vminps ymm6, ymm6, ymm2
    vextractf128 xmm7, ymm6, 1
    vminps xmm6, xmm6, xmm7
    vshufps xmm7, xmm6, xmm6, 0x4E
    vminps xmm6, xmm6, xmm7
    vshufps xmm7, xmm6, xmm6, 0xB1
    vminss xmm6, xmm6, xmm7
    vbroadcastss zmm7, xmm6
    vcmpps k1, zmm2, zmm7, 0
    vpcompressd zmm3{k1}{z}, zmm3
    vmovd eax, xmm3
    vmovaps xmm0, xmm6
%endif
    ret

take_path:
    lea r8, [T + NN_ID]
    mov ecx, [r8 + rax * 4]
    lea r8, [T + NN_X0]
    lea r9, [T + NN_Y0]
    lea r10, [T + NN_X1]
    lea r11, [T + NN_Y1]
    vcvtsi2ss xmm0, FP_SRC, dword [T + TC.posx]
    vcvtsi2ss xmm1, FP_SRC, dword [T + TC.posy]
    vsubss xmm2, xmm0, [r8 + rax * 4]
    vsubss xmm3, xmm1, [r9 + rax * 4]
    vmulss xmm2, xmm2, xmm2
    vfmadd231ss xmm2, xmm3, xmm3
    vsubss xmm4, xmm0, [r10 + rax * 4]
    vsubss xmm5, xmm1, [r11 + rax * 4]
    vmulss xmm4, xmm4, xmm4
    vfmadd231ss xmm4, xmm5, xmm5
    xor edx, edx
    vucomiss xmm4, xmm2
    setb dl
%macro MOVE_END 1
    mov ebx, [%1 + rsi * 4]
    mov [%1 + rax * 4], ebx
%endmacro
    MOVE_END r8
    MOVE_END r9
    MOVE_END r10
    MOVE_END r11
    mov ebx, [T + NN_ID + rsi * 4]
    mov [T + NN_ID + rax * 4], ebx
    vmovss xmm0, [far_away]
    vmovss [r8 + rsi * 4], xmm0
    vmovss [r10 + rsi * 4], xmm0
    jmp emit_path

measure:
    vxorpd xmm9, xmm9, xmm9
    lea r8, [T + PA_S]
    lea r9, [T + PA_C]
    lea r10, [T + PA_R]
    lea r11, [T + PV_X]
    lea rbx, [T + PV_Y]
    xor ecx, ecx
.path:
    cmp ecx, [T + TC.npath]
    jae .done
    mov edx, [r8 + rcx * 4]
    mov esi, [r9 + rcx * 4]
    dec esi
    cmp byte [T + PA_SPLIT + rcx], 1
    je .split
%ifdef AVX2
%include "src-avx2/measure.inc"
%else
    vpxorq zmm8, zmm8, zmm8
.segment:
    mov eax, 8
    cmp esi, eax
    cmovb eax, esi
    mov ebp, 0xFF
    bzhi ebp, ebp, eax
    kmovb k1, ebp
    vmovdqu ymm0, [r11 + rdx * 4 + 4]
    vmovdqu ymm1, [rbx + rdx * 4 + 4]
    vpsubd ymm0, ymm0, [r11 + rdx * 4]
    vpsubd ymm1, ymm1, [rbx + rdx * 4]
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm0, zmm0, zmm0
    vfmadd231pd zmm0, zmm1, zmm1
    vsqrtpd zmm0, zmm0
    vaddpd zmm8{k1}, zmm8, zmm0
    add edx, 8
    sub esi, eax
    jnz .segment
    vextractf64x4 ymm0, zmm8, 1
    vaddpd ymm0, ymm0, ymm8
%endif
    vextractf128 xmm1, ymm0, 1
    vaddpd xmm0, xmm0, xmm1
    vhaddpd xmm0, xmm0, xmm0
    mov eax, [r10 + rcx * 4]
    lea rsi, [role_speed]
    vdivsd xmm0, xmm0, [rsi + rax * 8]
    vaddsd xmm9, xmm9, xmm0
.next:
    vucomisd xmm9, [full_speed_time]
    jae .done
    inc ecx
    jmp .path
.split:
    LOADPT xmm0, r11, rbx, rdx
    lea rbp, [role_speed]
.piece:
    movzx eax, byte [T + PV_ROLE + rdx]
    inc edx
    LOADPT xmm1, r11, rbx, rdx
    vsubpd xmm0, xmm0, xmm1
    vmulpd xmm0, xmm0, xmm0
    vhaddpd xmm0, xmm0, xmm0
    vsqrtsd xmm0, xmm0, xmm0
    vdivsd xmm0, xmm0, [rbp + rax * 8]
    vaddsd xmm9, xmm9, xmm0
    vmovapd xmm0, xmm1
    dec esi
    jnz .piece
    jmp .next
.done:
    vmulsd xmm9, xmm9, [per_unit]
    vdivsd xmm9, xmm9, [layer_seconds]
    vminsd xmm9, xmm9, [one]
    vmovsd [T + TC.speed_scale], xmm9
    ret

put_nl:
    mov byte [OUT], 10
    inc OUT
    ret

do_retract:
    cmp dword [retract_um], 0
    je retract_done
    TEXT text_retract
    jmp retract_amount
do_prime:
    cmp dword [retract_um], 0
    je retract_done
    TEXT text_prime
retract_amount:
    mov eax, [retract_um]
    call put_fixed
    TEXT text_speed
    mov eax, [retract_f]
    call put_uint
    jmp put_nl
retract_done:
    ret

lift:
    cmp eax, [z_limit]
    cmova eax, [z_limit]
    TEXT text_lift
    call put_fixed
    TEXT text_lift_speed
    ret

emit_layer:
    push OUT
    call measure
    pop OUT
%ifndef AVX2
    call emit_constants
%endif
    mov dword [T + TC.layer_z], 0
    cmp dword [supports], 0
    je .main_header
    mov ecx, [T + TC.npath]
    lea rsi, [T + PA_R]
.search:
    dec ecx
    js .main_header
    cmp dword [rsi + rcx * 4], ROLE_LOW
    jne .search
    TEXT text_layer
    mov eax, [T + TC.layer]
    test eax, eax
    jz .on_bed
    imul eax, [height_um]
    add eax, [first_um]
    mov ecx, [height_um]
    shr ecx, 2
    sub eax, ecx
    jmp .low_z
.on_bed:
    mov eax, [first_um]
    shr eax, 1
.low_z:
    mov [T + TC.layer_z], eax
    call put_fixed
    TEXT text_height
    mov eax, [height_um]
    cmp dword [T + TC.layer], 0
    cmove eax, [first_um]
    shr eax, 1
    call put_fixed
    call put_nl
    jmp .layer_setup
.main_header:
    TEXT text_layer
    mov eax, [T + TC.layer]
    imul eax, [height_um]
    add eax, [first_um]
    call put_fixed
    TEXT text_height
    mov eax, [height_um]
    cmp dword [T + TC.layer], 0
    cmove eax, [first_um]
    call put_fixed
    call put_nl
.layer_setup:
    mov eax, [T + TC.layer]
    imul eax, [height_um]
    add eax, [first_um]
    mov [T + TC.full_z], eax
    cmp dword [T + TC.layer_z], 0
    jne .flow_setup
    mov [T + TC.layer_z], eax
.flow_setup:
    mov eax, [height_um]
    mov rcx, [flow_per_width]
    mov rdx, [cap_loss]
    cmp dword [T + TC.layer], 0
    jne .normal
    mov eax, [first_um]
    mov rcx, [first_flow]
    mov rdx, [first_loss]
.normal:
    mov [T + TC.height], eax
    mov [T + TC.flow], rcx
    mov [T + TC.loss], rdx
    mov ecx, [T + TC.layer]
    test ecx, ecx
    jz .no_fan
    cmp ecx, 3
    ja .no_fan
    TEXT text_fan
    mov eax, [fan_pwm]
    imul eax, ecx
    inc eax
    xor edx, edx
    mov ecx, 3
    div ecx
    call put_uint
    call put_nl
.no_fan:
    cmp dword [T + TC.npath], 0
    jne .some
    ret
.some:
    call do_retract
    mov eax, [T + TC.layer_z]
    add eax, [hop_um]
    call lift
    mov rax, [cost_retract]
    mov [T + TC.seconds], rax
    mov dword [T + TC.last_role], -1
    mov dword [T + TC.last_width], -1
    mov dword [T + TC.save], 1
    vxorpd xmm0, xmm0, xmm0
    vmovsd [T + TC.filament], xmm0
    mov eax, [bed_limit + 4]
    mov [T + TC.posy], eax
    mov eax, [bed_limit]
    shr eax, 1
    mov [T + TC.posx], eax
    cmp dword [seam], 2
    jne .positioned
    mov rax, [last_xy]
    mov [T + TC.posx], rax
.positioned:
    mov eax, [T + TC.layer_z]
    cmp eax, [T + TC.full_z]
    je .adhesion
    mov eax, 1 << ROLE_LOW
    call emit_group
    TEXT text_layer
    mov eax, [T + TC.full_z]
    call put_fixed
    TEXT text_height
    mov eax, [T + TC.height]
    call put_fixed
    call put_nl
    mov eax, [T + TC.full_z]
    mov [T + TC.layer_z], eax
    call lift
.adhesion:
    cmp dword [T + TC.layer], 0
    jne .supports
    mov eax, 1 << ROLE_SKIRT
    call emit_group
    mov eax, 1 << ROLE_BRIM
    call emit_group
.supports:
    cmp dword [supports], 0
    je .walls
    mov eax, 1 << ROLE_SUPPORT | 1 << ROLE_INTERFACE | 1 << ROLE_FOOT
    call emit_group
.walls:
    push OUT
    mov dword [T + TC.nn_n], 0
    mov eax, 1 << ROLE_INNER
    call nn_build
    mov [T + TC.save + 8], eax
    mov eax, 1 << ROLE_OUTER | 1 << ROLE_OVERHANG
    call nn_build
    mov [T + TC.save + 12], eax
    mov eax, [T + TC.nn_first]
    mov [T + TC.save + 20], eax
    pop OUT
.wall:
    vbroadcastss xmm15, [plus_inf]
    vmovaps xmm14, xmm15
    cmp dword [T + TC.save + 8], 0
    je .no_inner
    xor eax, eax
    mov edx, [T + TC.save + 8]
    call nn_find
    mov ebp, eax
    vsqrtss xmm15, xmm0, xmm0
.no_inner:
    cmp dword [T + TC.save + 12], 0
    je .no_outer
    mov eax, [T + TC.save + 20]
    mov edx, [T + TC.nn_n]
    call nn_find
    mov ebx, eax
    vsqrtss xmm14, xmm0, xmm0
.no_outer:
    mov eax, [T + TC.save + 8]
    add eax, [T + TC.save + 12]
    jz .walls_done
    vaddss xmm14, xmm14, [inner_first]
    vucomiss xmm15, xmm14
    ja .outer
    cmp dword [T + TC.save + 8], 0
    je .outer
    dec dword [T + TC.save + 8]
    mov esi, [T + TC.save + 8]
    mov eax, ebp
    call take_path
    jmp .wall
.outer:
    dec dword [T + TC.save + 12]
    dec dword [T + TC.nn_n]
    mov esi, [T + TC.nn_n]
    mov eax, ebx
    call take_path
    jmp .wall
.walls_done:
    mov eax, 1 << ROLE_GAP | 1 << ROLE_BOTTOM | 1 << ROLE_SOLID | 1 << ROLE_SPARSE | 1 << ROLE_TOP | 1 << ROLE_BRIDGE
    cmp dword [T + TC.grounded], 0
    jne .backed
    cmp dword [supports], 0
    je .mixed
.backed:
    call emit_group
    xor eax, eax
.mixed:
    or eax, 1 << ROLE_ROOF
    call emit_group
    mov eax, [T + TC.layer]
    mov rcx, [layer_filament]
    vmovsd xmm0, [T + TC.filament]
    vmovsd [rcx + rax * 8], xmm0
    imul eax, eax, LAYER_BYTES
    add rax, [layers]
    mov rcx, [T + TC.seconds]
    mov [rax + LAYER.time], rcx
    mov rcx, [T + TC.first_xy]
    mov [rax + LAYER.start], rcx
    mov rcx, [T + TC.save + 32]
    mov [rax + LAYER.end], rcx
    ret

emit_group:
    push OUT
    mov dword [T + TC.nn_n], 0
    call nn_build
    pop OUT
.rest:
    mov edx, [T + TC.nn_n]
    test edx, edx
    jz .finished
    xor eax, eax
    call nn_find
    dec dword [T + TC.nn_n]
    mov esi, [T + TC.nn_n]
    call take_path
    jmp .rest
.finished:
    ret

emit_chunk:
    push rcx
    push rdx
    call next_chunk
    pop rdx
    pop rcx
emit_path:
    cmp OUT, [T + TC.out_limit]
    jae emit_chunk
    lea r8, [T + PA_S]
    mov esi, [r8 + rcx * 4]
    lea r8, [T + PA_C]
    mov r12d, [r8 + rcx * 4]
    lea r8, [T + PA_R]
    mov r13d, [r8 + rcx * 4]
    lea r8, [T + PA_W]
    vmovss xmm12, [r8 + rcx * 4]
    movzx eax, byte [T + PA_SPLIT + rcx]
    push rax
    push rbx
    push rbp
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    lea r8, [r8 + rsi * 4]
    lea r9, [r9 + rsi * 4]
    cmp dword [seam], 2
    jne .selected
    call nearest_vertex
.selected:
    pop rbp
    pop rbx
    pop rax
    test eax, eax
    jz emit_span
    cmp eax, 4
    je .links
    cmp eax, 1
    je .roles
    mov ecx, [r8 + rdx * 4]
    sub ecx, [T + TC.posx]
    add ecx, 100
    cmp ecx, 200
    ja .orient
    mov ecx, [r9 + rdx * 4]
    sub ecx, [T + TC.posy]
    add ecx, 100
    cmp ecx, 200
    jbe emit_span
.orient:
    lea edx, [rax - 2]
    jmp emit_span
.links:
    lea r10, [T + PV_ROLE + rsi]
    test edx, edx
    jnz .back
.front:
    mov ecx, 2
.next_front:
    cmp ecx, r12d
    jae emit_span
    cmp byte [r10 + rcx - 1], 0
    jne .forward_piece
    add ecx, 2
    jmp .next_front
.forward_piece:
    sub r12d, ecx
    push r12
    lea rax, [r8 + rcx * 4]
    push rax
    lea rax, [r9 + rcx * 4]
    push rax
    add r10, rcx
    mov r12d, ecx
    jmp .part
.back:
    mov ecx, r12d
.next_back:
    sub ecx, 2
    jz emit_span
    cmp byte [r10 + rcx - 1], 0
    je .next_back
    push rcx
    push r8
    push r9
    lea r8, [r8 + rcx * 4]
    lea r9, [r9 + rcx * 4]
    sub r12d, ecx
.part:
    push r10
    push rdx
    push rsi
    push r13
    vmovd eax, xmm12
    push rax
    call emit_span
    pop rax
    vmovd xmm12, eax
    pop r13
    pop rsi
    pop rdx
    pop r10
    pop r9
    pop r8
    pop r12
    test edx, edx
    jnz .back
    jmp .front
.roles:
    lea r10, [T + PV_ROLE + rsi]
    lea rax, [T + E_X]
    cmp r8, rax
    jne .run
    lea r10, [T + RAW_SRC]
.run:
    movzx r13d, byte [r10]
    mov ecx, 1
.more:
    lea eax, [rcx + 1]
    cmp eax, r12d
    jae emit_span
    cmp [r10 + rcx], r13b
    jne .cut
    inc ecx
    jmp .more
.cut:
    sub r12d, ecx
    push r12
    lea rax, [r8 + rcx * 4]
    push rax
    lea rax, [r9 + rcx * 4]
    push rax
    add r10, rcx
    push r10
    push rsi
    vmovd eax, xmm12
    push rax
    lea r12d, [rcx + 1]
    call emit_span
    pop rax
    vmovd xmm12, eax
    pop rsi
    pop r10
    pop r9
    pop r8
    pop r12
    xor edx, edx
    jmp .run

emit_span:
    push rbx
    push rbp
%ifdef AVX2
    vbroadcastsd ymm10, [per_hundred]
%else
    vbroadcastsd zmm10, [per_hundred]
%endif
    lea r10, [T + UMX]
    lea r11, [T + UMY]
    xor ecx, ecx
    test edx, edx
    jnz .reversed
    mov eax, r12d
    dec eax
    mov eax, [r8 + rax * 4]
    mov [T + TC.posx], eax
    mov eax, r12d
    dec eax
    mov eax, [r9 + rax * 4]
    mov [T + TC.posy], eax
%ifdef AVX2
%include "src-avx2/flow.inc"
%else
.forward:
    vcvtdq2pd zmm0, [r8 + rcx * 4]
    vcvtdq2pd zmm1, [r9 + rcx * 4]
    vmulpd zmm0, zmm0, zmm10
    vmulpd zmm1, zmm1, zmm10
    vcvtpd2dq ymm0, zmm0
    vcvtpd2dq ymm1, zmm1
    vmovdqu [r10 + rcx * 4], ymm0
    vmovdqu [r11 + rcx * 4], ymm1
    add ecx, 8
    cmp ecx, r12d
    jb .forward
    jmp .converted
.reversed:
    mov eax, [r8]
    mov [T + TC.posx], eax
    mov eax, [r9]
    mov [T + TC.posy], eax
    vmovdqu ymm11, [backwards]
    mov eax, r12d
.backward:
    movsxd rbx, eax
    vpermd ymm0, ymm11, [r8 + rbx * 4 - 32]
    vpermd ymm1, ymm11, [r9 + rbx * 4 - 32]
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm0, zmm0, zmm10
    vmulpd zmm1, zmm1, zmm10
    vcvtpd2dq ymm0, zmm0
    vcvtpd2dq ymm1, zmm1
    vmovdqu [r10 + rcx * 4], ymm0
    vmovdqu [r11 + rcx * 4], ymm1
    sub eax, 8
    add ecx, 8
    cmp ecx, r12d
    jb .backward
.converted:
    vbroadcastsd zmm13, [T + TC.flow]
    vbroadcastsd zmm14, [T + TC.loss]
    cmp r13d, ROLE_ROOF
    je .bead
    cmp r13d, ROLE_FOOT
    jb .bead
    vmulpd zmm13, zmm13, [half]{1to8}
    vmulpd zmm14, zmm14, [half]{1to8}
.bead:
    lea rbp, [T + UMC]
    mov dword [T + TC.save + 40], 0
    vxorps xmm0, xmm0, xmm0
    vucomiss xmm12, xmm0
    jne .constant
    lea r8, [T + PV_W]
    lea r8, [r8 + rsi * 4]
    mov dword [T + TC.save + 40], 1
    xor ecx, ecx
    mov eax, r12d
    vmovss xmm12, [r8]
.widths:
    test edx, edx
    jnz .widths_back
    vcvtps2pd zmm0, [r8 + rcx * 4]
    jmp .widths_store
.widths_back:
    movsxd rbx, eax
    vpermps ymm0, ymm11, [r8 + rbx * 4 - 32]
    vcvtps2pd zmm0, ymm0
    sub eax, 8
.widths_store:
    vsubpd zmm0, zmm0, zmm14
    vmulpd zmm0, zmm0, zmm13
    vmovupd [rbp + rcx * 8], zmm0
    add ecx, 8
    cmp ecx, r12d
    jb .widths
    xor ecx, ecx
    vbroadcastsd zmm9, [half]
.average:
    vmovupd zmm0, [rbp + rcx * 8]
    vaddpd zmm0, zmm0, [rbp + rcx * 8 + 8]
    vmulpd zmm0, zmm0, zmm9
    vmovupd [rbp + rcx * 8], zmm0
    add ecx, 8
    cmp ecx, r12d
    jb .average
    jmp .flow
.constant:
    vcvtss2sd xmm0, xmm0, xmm12
    vsubsd xmm0, xmm0, xmm14
    vmulsd xmm0, xmm0, xmm13
    vmovsd [rbp], xmm0
    vbroadcastsd zmm6, xmm0
.flow:
    lea r8, [T + UME]
    lea ebx, [r12 - 1]
%endif
%ifdef AVX2
%include "src-avx2/lengths.inc"
%else
    vpxorq zmm16, zmm16, zmm16
    vpxorq zmm9, zmm9, zmm9
    vpxor xmm8, xmm8, xmm8
    vpxorq zmm7, zmm7, zmm7
    xor ecx, ecx
    cmp dword [T + TC.save + 40], 0
    jne .lengths_var
.lengths:
    vmovdqu ymm0, [r10 + rcx * 4 + 4]
    vmovdqu ymm1, [r11 + rcx * 4 + 4]
    vpsubd ymm0, ymm0, [r10 + rcx * 4]
    vpsubd ymm1, ymm1, [r11 + rcx * 4]
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm0, zmm0, zmm0
    vfmadd231pd zmm0, zmm1, zmm1
    vsqrtpd zmm0, zmm0
    mov eax, ebx
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFF
    bzhi edx, edx, eax
    kmovb k1, edx
    vaddpd zmm16{k1}, zmm16, zmm0
    vmulpd zmm0{k1}{z}, zmm0, zmm6
    valignq zmm1, zmm0, zmm7, 7
    vaddpd zmm0, zmm0, zmm1
    valignq zmm1, zmm0, zmm7, 6
    vaddpd zmm0, zmm0, zmm1
    valignq zmm1, zmm0, zmm7, 4
    vaddpd zmm0, zmm0, zmm1
    vaddpd zmm0, zmm0, zmm9
    vextractf64x4 ymm9, zmm0, 1
    vpermpd ymm9, ymm9, 0xFF
    vbroadcastsd zmm9, xmm9
    vcvtpd2dq ymm1, zmm0
    valignd ymm2, ymm1, ymm8, 7
    vpsubd ymm2, ymm1, ymm2
    vmovdqa ymm8, ymm1
    vmovdqu [r8 + rcx * 4], ymm2
    add ecx, 8
    cmp ecx, ebx
    jb .lengths
    jmp .lengths_done
.lengths_var:
    vmovdqu ymm0, [r10 + rcx * 4 + 4]
    vmovdqu ymm1, [r11 + rcx * 4 + 4]
    vpsubd ymm0, ymm0, [r10 + rcx * 4]
    vpsubd ymm1, ymm1, [r11 + rcx * 4]
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm0, zmm0, zmm0
    vfmadd231pd zmm0, zmm1, zmm1
    vsqrtpd zmm0, zmm0
    mov eax, ebx
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFF
    bzhi edx, edx, eax
    kmovb k1, edx
    vaddpd zmm16{k1}, zmm16, zmm0
    vmulpd zmm0{k1}{z}, zmm0, [rbp + rcx * 8]
    valignq zmm1, zmm0, zmm7, 7
    vaddpd zmm0, zmm0, zmm1
    valignq zmm1, zmm0, zmm7, 6
    vaddpd zmm0, zmm0, zmm1
    valignq zmm1, zmm0, zmm7, 4
    vaddpd zmm0, zmm0, zmm1
    vaddpd zmm0, zmm0, zmm9
    vextractf64x4 ymm9, zmm0, 1
    vpermpd ymm9, ymm9, 0xFF
    vbroadcastsd zmm9, xmm9
    vcvtpd2dq ymm1, zmm0
    valignd ymm2, ymm1, ymm8, 7
    vpsubd ymm2, ymm1, ymm2
    vmovdqa ymm8, ymm1
    vmovdqu [r8 + rcx * 4], ymm2
    add ecx, 8
    cmp ecx, ebx
    jb .lengths_var
.lengths_done:
    vrndscalesd xmm9, xmm9, xmm9, 8
%endif
    vaddsd xmm0, xmm9, [T + TC.filament]
    vmovsd [T + TC.filament], xmm0

    mov ebp, ebx
    lea rsi, [T + UMX]
    lea r11, [T + UMY]
    lea r14, [T + UME]
    mov eax, [rsi]
    mov edx, [r11]
    call travel

    cmp r13d, [T + TC.last_role]
    je .same_role
    mov eax, [T + TC.last_role]
    mov [T + TC.last_role], r13d
    cmp r13d, ROLE_ROOF
    je .full_height
    cmp r13d, ROLE_FOOT
    jae .half_height
.full_height:
    cmp eax, ROLE_ROOF
    je .role
    cmp eax, ROLE_FOOT
    jl .role
    mov eax, [T + TC.height]
    jmp .change_height
.half_height:
    mov eax, [T + TC.height]
    shr eax, 1
.change_height:
    push rsi
    dec OUT
    TEXT text_height
    call put_fixed
    call put_nl
    pop rsi
.role:
    lea r8, [role_text]
    mov eax, r13d
    shl eax, 5
    vmovdqu ymm0, [r8 + rax]
    vmovdqu [OUT], ymm0
    movzx eax, byte [r8 + rax + 31]
    add OUT, rax
.same_role:
    cmp dword [T + TC.save + 40], 0
    jne .same_width
    vmulss xmm0, xmm12, [thousand_s]
    vcvtss2si eax, xmm0
    cmp eax, [T + TC.last_width]
    je .same_width
    mov [T + TC.last_width], eax
    push rax
    TEXT text_width
    pop rax
    push rsi
    call put_fixed
    pop rsi
    mov byte [OUT], 10
    inc OUT
.same_width:
    mov dword [OUT], 'G1 F'
    add OUT, 4
    lea r8, [role_speed]
    vmovsd xmm0, [r8 + r13 * 8]
    vmulsd xmm0, xmm0, [T + TC.speed_scale]
    vmaxsd xmm0, xmm0, [slowest]
    vminsd xmm0, xmm0, [r8 + r13 * 8]
    cmp dword [T + TC.layer], 0
    jne .fast
    vminsd xmm0, xmm0, [first_speed]
.fast:
    vmulsd xmm0, xmm0, [sixty]
    lea r8, [T + UMC]
    vmovsd xmm1, [r8]
    cmp dword [T + TC.save + 40], 0
    je .limit
    mov ecx, ebp
.widest:
    dec ecx
    vmaxsd xmm1, xmm1, [r8 + rcx * 8]
    jnz .widest
.limit:
    vmovsd xmm2, [flow_limit]
    vdivsd xmm2, xmm2, xmm1
    vroundsd xmm2, xmm2, xmm2, 9
    vminsd xmm0, xmm0, xmm2
    vcvtsd2si eax, xmm0
    vcvtsi2sd xmm0, xmm0, eax
%ifdef AVX2
    vaddpd ymm1, ymm11, ymm10
%else
    vextractf64x4 ymm1, zmm16, 1
    vaddpd ymm1, ymm1, ymm16
%endif
    vextractf128 xmm2, ymm1, 1
    vaddpd xmm1, xmm1, xmm2
    vhaddpd xmm1, xmm1, xmm1
    vmulsd xmm1, xmm1, [sixty]
    vdivsd xmm1, xmm1, [thousand]
    vdivsd xmm1, xmm1, xmm0
    vaddsd xmm1, xmm1, [T + TC.seconds]
    vmovsd [T + TC.seconds], xmm1
    push rsi
    call put_uint
    pop rsi
    mov byte [OUT], 10
    inc OUT
    xor r8d, r8d
%ifdef AVX2
    lea rbx, [lut_int]
    lea r12, [lut_dot]
    lea r13, [lut_dot2]
    cmp dword [T + TC.save + 40], 0
    jne .line_var
.line_const:
    mov eax, [rsi + r8 * 4 + 4]
    mov edx, [r11 + r8 * 4 + 4]
    cmp eax, [rsi + r8 * 4]
    jne .const_emit
    cmp edx, [r11 + r8 * 4]
    je .const_next
.const_emit:
    MOVE_LINE 1
.const_next:
    inc r8d
    cmp r8d, ebp
    jb .line_const
    pop rbp
    pop rbx
    ret
.line_var:
    mov eax, [rsi + r8 * 4 + 4]
    mov edx, [r11 + r8 * 4 + 4]
    cmp eax, [rsi + r8 * 4]
    jne .tag_width
    cmp edx, [r11 + r8 * 4]
    je .var_next
.tag_width:
    lea rcx, [T + UMC]
    vmovsd xmm0, [rcx + r8 * 8]
    vdivsd xmm0, xmm0, xmm13
    vaddsd xmm0, xmm0, xmm14
    vmulsd xmm0, xmm0, [thousand]
    vcvtsd2si ecx, xmm0
    mov r9d, ecx
    sub r9d, [T + TC.last_width]
    add r9d, 10
    cmp r9d, 20
    jbe .tagged
    mov [T + TC.last_width], ecx
    push rax
    push rdx
    push rsi
    push r8
    push rcx
    TEXT text_width
    pop rax
    call put_fixed
    mov byte [OUT], 10
    inc OUT
    pop r8
    pop rsi
    pop rdx
    pop rax
.tagged:
    MOVE_LINE 1
.var_next:
    inc r8d
    cmp r8d, ebp
    jb .line_var
    pop rbp
    pop rbx
    ret
%else
    cmp dword [T + TC.save + 40], 0
    jne .line_var
    lea r12d, [rbp - 1]
    mov ebx, [leading_line]
.line2:
    cmp r8d, r12d
    jae .line_tail
    mov rax, [rsi + r8 * 4]
    xor rax, [rsi + r8 * 4 + 4]
    mov rdx, [r11 + r8 * 4]
    xor rdx, [r11 + r8 * 4 + 4]
    or rax, rdx
    test eax, eax
    jz .line_one
    shr rax, 32
    jz .line_one
    vmovq xmm0, [rsi + r8 * 4 + 4]
    vmovq xmm1, [r11 + r8 * 4 + 4]
    vmovq xmm2, [r14 + r8 * 4]
    vpunpckldq xmm0, xmm0, xmm1
    vpxord xmm3, xmm3, xmm3
    vpunpckldq xmm2, xmm2, xmm3
    vpunpcklqdq xmm4, xmm0, xmm2
    vpunpckhqdq xmm5, xmm0, xmm2
    vinserti128 ymm3, ymm4, xmm5, 1
    vpermd zmm6, zmm29, zmm3
    vpcmpud k2, zmm6, zmm28, 5
    vpmovzxdq zmm0, ymm3
    kmovw eax, k2
    movzx ecx, al
    pdep ecx, ecx, ebx
    or ecx, 0x7FBF9FCF
    kmovd k3, ecx
    shr eax, 8
    pdep eax, eax, ebx
    or eax, 0x7FBF9FCF
    kmovd k4, eax
    popcnt ecx, ecx
    popcnt eax, eax
    mov r10, OUT
    lea r9, [OUT + rcx]
    lea OUT, [r9 + rax]
    FMT_DIGITS
    vmovdqa64 zmm4, zmm25
    vmovdqa64 zmm5, zmm26
    vpermi2b zmm4, zmm0, zmm24
    vpermi2b zmm5, zmm0, zmm24
    vpcompressb ymm4{k3}{z}, ymm4
    vpcompressb ymm5{k4}{z}, ymm5
    vmovdqu [r10], ymm4
    vmovdqu [r9], ymm5
    add r8d, 2
    jmp .line2
.line_one:
    mov eax, [rsi + r8 * 4 + 4]
    mov edx, [r11 + r8 * 4 + 4]
    cmp eax, [rsi + r8 * 4]
    jne .one_emit
    cmp edx, [r11 + r8 * 4]
    je .one_next
.one_emit:
    vmovd xmm3, eax
    vpinsrd xmm3, xmm3, edx, 1
    vpinsrd xmm3, xmm3, [r14 + r8 * 4], 2
    vpermd ymm6, ymm29, ymm3
    vpcmpud k2, ymm6, ymm28, 5
    vpmovzxdq zmm0, ymm3
    kmovb ecx, k2
    pdep ecx, ecx, ebx
    or ecx, 0x7FBF9FCF
    kmovd k3, ecx
    popcnt ecx, ecx
    FMT_DIGITS
    vmovdqa64 zmm4, zmm25
    vpermi2b zmm4, zmm0, zmm24
    vpcompressb ymm4{k3}{z}, ymm4
    vmovdqu [OUT], ymm4
    add OUT, rcx
.one_next:
    inc r8d
    jmp .line2
.line_tail:
    cmp r8d, ebp
    jae .line_done
    mov eax, [rsi + r8 * 4 + 4]
    mov edx, [r11 + r8 * 4 + 4]
    cmp eax, [rsi + r8 * 4]
    jne .tail_emit
    cmp edx, [r11 + r8 * 4]
    je .line_done
.tail_emit:
    vmovd xmm3, eax
    vpinsrd xmm3, xmm3, edx, 1
    vpinsrd xmm3, xmm3, [r14 + r8 * 4], 2
    vpermd ymm6, ymm29, ymm3
    vpcmpud k2, ymm6, ymm28, 5
    vpmovzxdq zmm0, ymm3
    kmovb ecx, k2
    pdep ecx, ecx, ebx
    or ecx, 0x7FBF9FCF
    kmovd k3, ecx
    popcnt ecx, ecx
    FMT_DIGITS
    vmovdqa64 zmm4, zmm25
    vpermi2b zmm4, zmm0, zmm24
    vpcompressb ymm4{k3}{z}, ymm4
    vmovdqu [OUT], ymm4
    add OUT, rcx
.line_done:
    pop rbp
    pop rbx
    ret
.line_var:
    mov ebx, [leading_line]
.line_vloop:
    mov eax, [rsi + r8 * 4 + 4]
    mov edx, [r11 + r8 * 4 + 4]
    cmp eax, [rsi + r8 * 4]
    jne .tag_width
    cmp edx, [r11 + r8 * 4]
    je .var_next
.tag_width:
    lea rcx, [T + UMC]
    vmovsd xmm0, [rcx + r8 * 8]
    vdivsd xmm0, xmm0, xmm13
    vaddsd xmm0, xmm0, xmm14
    vmulsd xmm0, xmm0, [thousand]
    vcvtsd2si ecx, xmm0
    mov r9d, ecx
    sub r9d, [T + TC.last_width]
    add r9d, 10
    cmp r9d, 20
    jbe .tagged
    mov [T + TC.last_width], ecx
    push rax
    push rdx
    push rsi
    push r8
    push rcx
    TEXT text_width
    pop rax
    call put_fixed
    mov byte [OUT], 10
    inc OUT
    pop r8
    pop rsi
    pop rdx
    pop rax
.tagged:
    vmovd xmm3, eax
    vpinsrd xmm3, xmm3, edx, 1
    vpinsrd xmm3, xmm3, [r14 + r8 * 4], 2
    vpermd ymm6, ymm29, ymm3
    vpcmpud k2, ymm6, ymm28, 5
    vpmovzxdq zmm0, ymm3
    kmovb ecx, k2
    pdep ecx, ecx, ebx
    or ecx, 0x7FBF9FCF
    kmovd k3, ecx
    popcnt ecx, ecx
    FMT_DIGITS
    vmovdqa64 zmm4, zmm25
    vpermi2b zmm4, zmm0, zmm24
    vpcompressb ymm4{k3}{z}, ymm4
    vmovdqu [OUT], ymm4
    add OUT, rcx
.var_next:
    inc r8d
    cmp r8d, ebp
    jb .line_vloop
    pop rbp
    pop rbx
    ret
%endif

travel:
    push rsi
    push r11
    mov [T + TC.save + 24], eax
    mov [T + TC.save + 28], edx
    cmp dword [T + TC.save], 0
    je .again
    mov rcx, [T + TC.save + 24]
    mov [T + TC.first_xy], rcx
    jmp .move
.again:
    mov ecx, eax
    sub ecx, [T + TC.save + 32]
    movsxd rcx, ecx
    imul rcx, rcx
    mov r8d, edx
    sub r8d, [T + TC.save + 36]
    movsxd r8, r8d
    imul r8, r8
    add rcx, r8
    jz .stay
    vcvtsi2sd xmm0, xmm0, rcx
    vsqrtsd xmm0, xmm0, xmm0
    vmovsd xmm1, [cost_travel]
    vfmadd213sd xmm0, xmm1, [T + TC.seconds]
    vmovsd [T + TC.seconds], xmm0
    cmp rcx, [retract_least2]
    jb .move
    vaddsd xmm0, xmm0, [cost_retract]
    vmovsd [T + TC.seconds], xmm0
    call do_retract
    cmp dword [hop_um], 0
    je .no_hop
    mov eax, [T + TC.layer_z]
    add eax, [hop_um]
    call lift
.no_hop:
    mov eax, [T + TC.save + 24]
    mov edx, [T + TC.save + 28]
    mov dword [T + TC.save], 1
.move:
%ifdef AVX2
    MOVE_LINE 0
%else
    vmovd xmm3, eax
    vpinsrd xmm3, xmm3, edx, 1
    vpermd ymm6, ymm29, ymm3
    vpcmpud k2, ymm6, ymm28, 5
    vpmovzxdq zmm0, ymm3
    kmovb ecx, k2
    and ecx, 15
    pdep ecx, ecx, [leading_line]
    or ecx, 0x000F9FCF
    kmovd k3, ecx
    popcnt ecx, ecx
    FMT_DIGITS
    vmovdqa64 zmm4, zmm27
    vpermi2b zmm4, zmm0, zmm24
    vpcompressb ymm4{k3}{z}, ymm4
    vmovdqu [OUT], ymm4
    add OUT, rcx
%endif
    TEXT text_speed
    mov eax, [travel_f]
    call put_uint
    call put_nl
    cmp dword [T + TC.save], 0
    je .stay
    mov dword [T + TC.save], 0
    cmp dword [hop_um], 0
    je .prime
    mov eax, [T + TC.layer_z]
    call lift
.prime:
    call do_prime
.stay:
    pop r11
    pop rsi
    mov eax, [rsi + rbp * 4]
    mov [T + TC.save + 32], eax
    mov eax, [r11 + rbp * 4]
    mov [T + TC.save + 36], eax
    ret

free_chunk:
    lea r8, [free_chunks]
.scan:
    xor edx, edx
.word:
    mov rax, [r8 + rdx * 8]
    test rax, rax
    jnz .some
    inc edx
    cmp edx, OUT_CHUNKS / 64
    jb .word
    stc
    ret
.some:
    tzcnt rcx, rax
    shl edx, 6
    or ecx, edx
    cmp ecx, [last_chunk]
    je .last
.take:
    lock btr [r8], ecx
    jnc .scan
    clc
    ret
.last:
    mov eax, [write_next]
    cmp eax, [T + TC.layer]
    je .take
    stc
    ret

start_chunk:
    mov [T + TC.buffer], ecx
    mov eax, [top_chunk]
.higher:
    cmp eax, ecx
    jae .counted
    lock cmpxchg [top_chunk], ecx
    jne .higher
.counted:
    mov edi, ecx
    imul rdi, rdi, OUT_BYTES
    add rdi, [out_buffers]
    lea rax, [rdi + OUT_CHUNK]
    mov [T + TC.out_limit], rax
    ret

end_chunk:
    mov eax, [T + TC.buffer]
    mov edx, eax
    imul rdx, rdx, OUT_BYTES
    add rdx, [out_buffers]
    neg rdx
    add rdx, OUT
    lea r8, [chunk_bytes]
    mov [r8 + rax * 8], rdx
    lea r8, [chunk_next]
    mov [r8 + rax * 4], ecx
    ret

next_chunk:
    call free_chunk
    jc .none
    call end_chunk
    jmp start_chunk
.none:
    lea rax, [OUT + OUT_CHUNK]
    mov [T + TC.out_limit], rax
    ret

take_buffer:
    mov ebx, [write_gen]
    mov eax, 1
    lock xadd [held_layers], eax
    cmp eax, [layer_pool]
    jb .room
    mov ecx, [write_next]
    cmp ecx, [T + TC.layer]
    je .room
    cmp eax, OUT_LAYERS
    jae .wait
    cmp dword [write_lock], 0
    jne .wait
.room:
    call free_chunk
    jnc .taken
.wait:
    lock dec dword [held_layers]
    lock inc dword [full_waiters]
    mov edx, ebx
    lea rdi, [write_gen]
    call futex_wait
    lock dec dword [full_waiters]
    jmp take_buffer
.taken:
    mov rdx, [layer_buffer]
    mov eax, [T + TC.layer]
    mov [rdx + rax * 8], rcx
    jmp start_chunk

path_task:
    TRACE 4
    call path_layer
    cmp dword [supports], 0
    jne .built
    call settle_layer
.built:
    TRACE 0
    cmp dword [seam], 2
    jne .emit
.wait:
    mov edx, [emit_next]
    cmp edx, [T + TC.layer]
    je .emit
    lea rdi, [emit_next]
    call futex_wait
    jmp .wait
.emit:
    call take_buffer
    TRACE 5
    call emit_layer
    cmp dword [seam], 2
    jne .emitted
    cmp dword [T + TC.npath], 0
    je .advance
    mov rax, [T + TC.posx]
    mov [last_xy], rax
.advance:
    push rdi
    lock inc dword [emit_next]
    lea rdi, [emit_next]
    call wake_all
    pop rdi
.emitted:
    mov ecx, -1
    call end_chunk
    mov eax, [T + TC.layer]
    mov rdx, [layer_ended]
    mov dword [rdx + rax * 8], 1
    TRACE 6
    jmp drain

phase_paths:
    mov eax, 1
    lock xadd [next_path], eax
    cmp eax, [nlayers]
    jae .done
    mov [T + TC.layer], eax
    call path_task
    jmp phase_paths
.done:
    ret

buffers_freed:
    lock inc dword [write_gen]
    cmp dword [full_waiters], 0
    je .quiet
    lea rdi, [write_gen]
    jmp wake_all
.quiet:
    ret

drain:
    mov eax, 1
    xchg [write_lock], eax
    test eax, eax
    jnz .done
.next:
    mov ebx, [write_next]
    mov ecx, [write_chunk]
    lea r12, [T + SCRATCH]
    xor r13d, r13d
    xor r14d, r14d
    xor ebp, ebp
.gather:
    cmp ebx, [nlayers]
    jae .gathered
    test ecx, ecx
    jns .piece_ready
    mov rdx, [layer_ended]
    cmp dword [rdx + rbx * 8], 0
    je .gathered
    mov rcx, [layer_buffer]
    mov ecx, [rcx + rbx * 8]
.piece_ready:
    mov [T + CHUNK_IDS + r13 * 4], ecx
    mov edx, ecx
    imul rdx, rdx, OUT_BYTES
    add rdx, [out_buffers]
    mov [r12], rdx
    lea rdx, [chunk_bytes]
    mov rdx, [rdx + rcx * 8]
    mov [r12 + 8], rdx
    add r12, 16
    add rbp, rdx
    lea rdx, [chunk_next]
    mov ecx, [rdx + rcx * 4]
    mov edx, ecx
    shr edx, 31
    add ebx, edx
    add r14d, edx
    inc r13d
    cmp r13d, OUT_PIECES
    jb .gather
.gathered:
    mov [T + CHUNK_CURSOR], ecx
    mov [T + CHUNK_CURSOR + 4], r13d
    test r13d, r13d
    jz .unlock
    cmp dword [write_next], 0
    jne .header_sent
    cmp dword [write_chunk], 0
    jge .header_sent
    call open_output
    call write_header
.header_sent:
    mov edi, [out_fd]
    lea rsi, [T + SCRATCH]
    mov edx, r13d
    mov eax, SYS_writev
    syscall
    cmp rax, rbp
    jne .partial
.written:
    mov ecx, [T + CHUNK_CURSOR]
    mov [write_chunk], ecx
    mov [write_next], ebx
    mov edx, [T + CHUNK_CURSOR + 4]
    lea r8, [free_chunks]
.free:
    mov ecx, [T + CHUNK_IDS + rdx * 4 - 4]
    lock bts [r8], ecx
    dec edx
    jnz .free
    lock sub [held_layers], r14d
    call buffers_freed
    jmp .next
.partial:
    test rax, rax
    js write_failed
    lea r12, [T + SCRATCH]
.piece:
    mov rsi, [r12]
    mov rdx, [r12 + 8]
    add r12, 16
    cmp rax, rdx
    jb .rest
    sub rax, rdx
    jmp .piece_next
.rest:
    add rsi, rax
    sub rdx, rax
    call write_out
    xor eax, eax
.piece_next:
    dec r13d
    jnz .piece
    jmp .written
.unlock:
    xor eax, eax
    xchg [write_lock], eax
    mov ebx, [write_next]
    cmp ebx, [nlayers]
    jae .done
    mov rdx, [layer_ended]
    cmp dword [rdx + rbx * 8], 0
    jne drain
.done:
    ret

write_out:
    mov edi, [out_fd]
.again:
    mov eax, SYS_write
    syscall
    test rax, rax
    jle write_failed
    add rsi, rax
    sub rdx, rax
    jnz .again
    ret
write_failed:
    FAIL "panasm: cannot write the output"

open_output:
    mov rdi, [out_path]
    mov esi, 0x241
    mov edx, 0x1A4
    mov eax, SYS_open
    syscall
    test eax, eax
    js .failed
    mov [out_fd], eax
    ret
.failed:
    FAIL "panasm: cannot open the output file"

map_buffers:
    mov ecx, [ncpus]
    shr ecx, 1
    add ecx, 5
    mov eax, 1
    cmp dword [ncpus], 1
    cmove ecx, eax
    mov [layer_pool], ecx
    mov ecx, [nthreads]
    cmp dword [opt_threads], 0
    cmovne ecx, [ncpus]
    mov edx, [nlayers]
    mov rax, [layer_first]
    cmp qword [rax + rdx * 8], 1500000
    jb .ready
    mov [contour_limit], ecx
    shr ecx, 1
.ready:
    mov [contour_lead], ecx
    mov rsi, OUT_BYTES * OUT_CHUNKS
    call try_pages
    jb .mapped
    lea rdi, [free_chunks]
    mov ecx, OUT_CHUNKS / 64
    xor eax, eax
    rep stosq
    mov dword [free_chunks], 15
    mov dword [last_chunk], 3
    mov esi, 4 * OUT_BYTES
    call map_pages
.mapped:
    mov [out_buffers], rax
    cmp dword [ncpus], 1
    je .done
    mov rdi, rax
    mov edx, MADV_NOHUGEPAGE
    mov eax, SYS_madvise
    syscall
.done:
    ret

write_header:
    lea rdi, [header]
    lea rsi, [text_head]
    mov ecx, text_head_len
    rep movsb
    mov eax, [nlayers]
    add eax, [low_layer]
    call put_uint
    TEXT text_start
    vcvtsd2si eax, [bed_temp]
    call put_uint
    TEXT text_nozzle
    vcvtsd2si eax, [hotend]
    call put_uint
    TEXT text_home
    vcvtsd2si eax, [bed_temp]
    call put_uint
    TEXT text_wait
    vcvtsd2si eax, [hotend]
    call put_uint
    TEXT text_mode
    lea rsi, [header]
    mov rdx, rdi
    sub rdx, rsi
    jmp write_out

%ifdef STATS
print_stats:
    mov edx, [trace_count]
    shl edx, 4
    lea rsi, [trace]
    mov edi, 3
    mov eax, SYS_write
    syscall
    lea rdi, [stat_text]
    mov eax, [stat_retries]
    mov T, [arena]
    call put_uint
    mov byte [rdi], ' '
    inc rdi
    mov eax, [stat_broken]
    call put_uint
    xor ebx, ebx
.mark:
    mov byte [rdi], ' '
    inc rdi
    mov rax, [marks + rbx * 8 + 8]
    sub rax, [marks + rbx * 8]
    xor edx, edx
    mov ecx, 4400
    div rcx
    call put_uint
    inc ebx
    cmp ebx, 8
    jb .mark
    mov byte [rdi], 10
    inc rdi
    lea rsi, [stat_text]
    mov rdx, rdi
    sub rdx, rsi
    mov edi, 2
    mov eax, SYS_write
    syscall
    ret
%endif

write_footer:
    mov rdi, [out_buffers]
    TEXT text_stop
    call do_retract
    mov eax, [nlayers]
    dec eax
    imul eax, [height_um]
    add eax, [first_um]
    add eax, 5000
    mov edx, [z_limit]
    cmp eax, edx
    cmova eax, edx
    vcvtsi2sd xmm6, xmm6, eax
    vdivsd xmm6, xmm6, [thousand]
    vdivsd xmm6, xmm6, [twelve]
    vmovsd xmm0, [retract]
    vdivsd xmm0, xmm0, [retract_speed]
    vaddsd xmm6, xmm6, xmm0
    call lift
    TEXT text_end
    vxorpd xmm0, xmm0, xmm0
    vpxor xmm5, xmm5, xmm5
    mov ecx, [nlayers]
    mov rsi, [layer_filament]
    mov rbx, [layers]
.sum:
    vaddsd xmm0, xmm0, [rsi]
    cmp qword [rbx + LAYER.time], 0
    je .next
    vmovq xmm2, [rbx + LAYER.start]
    vpsubd xmm2, xmm2, xmm5
    vcvtdq2pd xmm2, xmm2
    vmulpd xmm2, xmm2, xmm2
    vhaddpd xmm2, xmm2, xmm2
    vsqrtsd xmm2, xmm2, xmm2
    vfmadd231sd xmm6, xmm2, [cost_travel]
    vaddsd xmm6, xmm6, [rbx + LAYER.time]
    vmovq xmm5, [rbx + LAYER.end]
.next:
    add rbx, LAYER_BYTES
    add rsi, 8
    dec ecx
    jnz .sum
    vxorpd xmm1, xmm1, xmm1
    vucomisd xmm0, xmm1
    ja .printed
    FAIL "panasm: nothing in this model is thick enough to print"
.printed:
    vmulsd xmm0, xmm0, [per_hundred]
    vmulsd xmm5, xmm0, [grams]
%ifdef AVX2
    vcvtsd2si rax, xmm0
%else
    vcvtsd2usi eax, xmm0
%endif
    call put_fixed
    TEXT text_grams
%ifdef AVX2
    vcvtsd2si rax, xmm5
%else
    vcvtsd2usi eax, xmm5
%endif
    call put_fixed
    TEXT text_time
%ifdef AVX2
    vcvtsd2si rax, xmm6
%else
    vcvtsd2usi eax, xmm6
%endif
    call put_uint
    TEXT text_seconds
%macro SETTING 1
    lea rsi, [%1]
    mov ecx, %1_len
    rep movsb
%endmacro
%macro VALUE 2
    SETTING %1
    vmovsd xmm0, [%2]
    vmulsd xmm0, xmm0, [thousand]
    vcvtsd2si eax, xmm0
    call put_fixed
%endmacro
    VALUE set_height, arg_height
    VALUE set_first, arg_first
    VALUE set_walls, arg_walls
    VALUE set_top, arg_top
    VALUE set_bottom, arg_bottom
    SETTING set_pattern
    lea rsi, [pattern_names]
    mov ecx, [pattern]
.pattern:
    test ecx, ecx
    jz .name
.skip:
    lodsb
    test al, al
    jnz .skip
    dec ecx
    jmp .pattern
.name:
    lodsb
    test al, al
    jz .named
    stosb
    jmp .name
.named:
    VALUE set_infill, arg_infill
    SETTING set_area
%macro DIM 1
    vmovsd xmm0, [%1]
    vmulsd xmm0, xmm0, [thousand]
    vcvtsd2si eax, xmm0
    call put_fixed
%endmacro
    DIM bed_x
    mov dword [rdi], 'x0,'
    add rdi, 3
    DIM bed_x
    mov byte [rdi], 'x'
    inc rdi
    DIM bed_y
    mov dword [rdi], ',0x'
    add rdi, 3
    DIM bed_y
    VALUE set_z, bed_z
    SETTING set_rest
    VALUE set_hotend, hotend
    VALUE set_bed, bed_temp
    VALUE set_retract, retract
    VALUE set_retract_speed, retract_speed
    VALUE set_hop, hop
    VALUE set_width, width_inner
    SETTING set_end
    mov rsi, [out_buffers]
    mov rdx, rdi
    sub rdx, rsi
    jmp write_out
