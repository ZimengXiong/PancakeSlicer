%define OUT rdi

%macro TEXT 1
    vmovdqu8 zmm0, [%1]
    vmovdqu8 [OUT], zmm0
    add OUT, %1_len
%endmacro

%macro DIGITS 3
    vpxor x%2, x%2, x%2
    vpmadd52luq z%2, %1, zmm30
    vmovdqa64 %1, %3
    vpmadd52huq %1, z%2, zmm29
%endmacro

put_uint:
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
    xor edx, edx
    mov ecx, 1000
    div ecx
    push rdx
    call put_uint
    pop rax
    test eax, eax
    jz .done
    mov byte [OUT], '.'
    xor edx, edx
    mov ecx, 100
    div ecx
    add eax, '0'
    mov [OUT + 1], al
    mov eax, edx
    xor edx, edx
    mov ecx, 10
    div ecx
    add eax, '0'
    add edx, '0'
    mov [OUT + 2], al
    mov [OUT + 3], dl
    add OUT, 4
.trim:
    cmp byte [OUT - 1], '0'
    jne .done
    dec OUT
    jmp .trim
.done:
    ret

emit_constants:
    mov eax, 0x5555
    kmovw k5, eax
    mov eax, 0x3EC00000
    kmovd k4, eax
    vmovdqu64 zmm30, [reciprocals]
    vpbroadcastq zmm29, [ten_q]
    vpbroadcastq zmm27, [ascii_zero]
    vmovdqu32 xmm28, [ascii_x]
    vinserti64x2 zmm28, zmm27, xmm28, 0
    vmovdqu64 zmm26, [line_order]
    vmovdqu64 zmm25, [e_order]
    vmovdqu32 ymm24, [leading]
    vmovdqu64 zmm23, [travel_order]
    ret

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
    vcvtsi2ss xmm0, xmm31, dword [rbx + rdx * 4]
    vcvtsi2ss xmm1, xmm31, dword [rbp + rdx * 4]
    vcvtsi2ss xmm2, xmm31, dword [rbx + rsi * 4]
    vcvtsi2ss xmm3, xmm31, dword [rbp + rsi * 4]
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
    vcvtsi2ss xmm0, xmm31, dword [T + TC.posx]
    vcvtsi2ss xmm1, xmm31, dword [T + TC.posy]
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
    ret

take_path:
    lea r8, [T + NN_ID]
    mov ecx, [r8 + rax * 4]
    lea r8, [T + NN_X0]
    lea r9, [T + NN_Y0]
    lea r10, [T + NN_X1]
    lea r11, [T + NN_Y1]
    vcvtsi2ss xmm0, xmm31, dword [T + TC.posx]
    vcvtsi2ss xmm1, xmm31, dword [T + TC.posy]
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
    vmovss xmm0, [far_away]
    vmovss [r8 + rax * 4], xmm0
    vmovss [r10 + rax * 4], xmm0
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
    vextractf128 xmm1, ymm0, 1
    vaddpd xmm0, xmm0, xmm1
    vhaddpd xmm0, xmm0, xmm0
    mov eax, [r10 + rcx * 4]
    lea rsi, [role_speed]
    vdivsd xmm0, xmm0, [rsi + rax * 8]
    vaddsd xmm9, xmm9, xmm0
    inc ecx
    jmp .path
.done:
    vmulsd xmm9, xmm9, [per_unit]
    vdivsd xmm9, xmm9, [layer_seconds]
    vminsd xmm9, xmm9, [one]
    vmovsd [T + TC.speed_scale], xmm9
    ret

emit_layer:
    push OUT
    call measure
    pop OUT
    call emit_constants
    TEXT text_layer
    mov eax, [T + TC.layer]
    inc eax
    imul eax, [height_um]
    push rax
    call put_fixed
    TEXT text_height
    mov eax, [height_um]
    call put_fixed
    mov byte [OUT], 10
    inc OUT
    pop rax
    cmp dword [T + TC.npath], 0
    jne .some
    ret
.some:
    push rax
    TEXT text_retract
    TEXT text_lift
    pop rax
    call put_fixed
    TEXT text_lift_speed
    cmp dword [T + TC.layer], 1
    jne .no_fan
    TEXT text_fan
.no_fan:
    mov dword [T + TC.last_role], -1
    mov dword [T + TC.last_width], -1
    mov dword [T + TC.save], 1
    vxorpd xmm0, xmm0, xmm0
    vmovsd [T + TC.filament], xmm0
    vmovsd xmm0, [arg_bed]
    vmulsd xmm0, xmm0, [units]
    vcvtsd2si eax, xmm0
    mov [T + TC.posy], eax
    shr eax, 1
    mov [T + TC.posx], eax

    push OUT
    mov dword [T + TC.nn_n], 0
    mov eax, 1 << ROLE_INNER
    call nn_build
    mov [T + TC.save + 8], eax
    mov eax, [T + TC.nn_n]
    mov [T + TC.save + 16], eax
    mov eax, 1 << ROLE_OUTER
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
    mov edx, [T + TC.save + 16]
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
    mov eax, ebp
    call take_path
    jmp .wall
.outer:
    dec dword [T + TC.save + 12]
    mov eax, ebx
    call take_path
    jmp .wall
.walls_done:
    push OUT
    mov dword [T + TC.nn_n], 0
    mov eax, 1 << ROLE_GAP | 1 << ROLE_BOTTOM | 1 << ROLE_SOLID | 1 << ROLE_SPARSE | 1 << ROLE_TOP
    call nn_build
    mov [T + TC.save + 8], eax
    pop OUT
.rest:
    cmp dword [T + TC.save + 8], 0
    je .finished
    dec dword [T + TC.save + 8]
    xor eax, eax
    mov edx, [T + TC.nn_n]
    call nn_find
    call take_path
    jmp .rest
.finished:
    mov eax, [T + TC.layer]
    mov rcx, [layer_filament]
    vmovsd xmm0, [T + TC.filament]
    vmovsd [rcx + rax * 8], xmm0
    ret

emit_path:
    push rbx
    push rbp
    lea r8, [T + PA_S]
    mov esi, [r8 + rcx * 4]
    lea r8, [T + PA_C]
    mov r12d, [r8 + rcx * 4]
    lea r8, [T + PA_R]
    mov r13d, [r8 + rcx * 4]
    lea r8, [T + PA_W]
    vmovss xmm12, [r8 + rcx * 4]
    vbroadcastsd zmm10, [per_hundred]
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    lea r8, [r8 + rsi * 4]
    lea r9, [r9 + rsi * 4]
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
    vbroadcastsd zmm13, [flow_per_width]
    vbroadcastsd zmm14, [cap_loss]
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
    vbroadcastsd zmm0, xmm0
    xor ecx, ecx
.fill_flow:
    vmovupd [rbp + rcx * 8], zmm0
    add ecx, 8
    cmp ecx, r12d
    jb .fill_flow
.flow:
    lea r8, [T + UME]
    lea ebx, [r12 - 1]
    vpxorq zmm9, zmm9, zmm9
    vpxor xmm8, xmm8, xmm8
    vpxorq zmm7, zmm7, zmm7
    xor ecx, ecx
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
    vmulpd zmm0, zmm0, [rbp + rcx * 8]
    mov eax, ebx
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFF
    bzhi edx, edx, eax
    kmovb k1, edx
    vmovapd zmm0{k1}{z}, zmm0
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
    mov [T + TC.last_role], r13d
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
    cmp dword [T + TC.layer], 0
    jne .fast
    vminsd xmm0, xmm0, [first_speed]
.fast:
    vmulsd xmm0, xmm0, [sixty]
    vcvtsd2si eax, xmm0
    push rsi
    call put_uint
    pop rsi
    mov byte [OUT], 10
    inc OUT
    xor r8d, r8d
.line:
    mov eax, [rsi + r8 * 4 + 4]
    mov edx, [r11 + r8 * 4 + 4]
    cmp eax, [rsi + r8 * 4]
    jne .moves
    cmp edx, [r11 + r8 * 4]
    je .line_next
.moves:
    cmp dword [T + TC.save + 40], 0
    jne .tag_width
.tagged:
    vmovd xmm3, eax
    vpinsrd xmm3, xmm3, edx, 1
    vmovd xmm4, [r14 + r8 * 4]
    vpshufd xmm3, xmm3, 0x50
    vinserti128 ymm3, ymm3, xmm4, 1
    vpcmpud k2, ymm3, ymm24, 5
    vpbroadcastd zmm0{k5}{z}, eax
    vpbroadcastd zmm1{k5}{z}, edx
    vpbroadcastd zmm2{k5}{z}, [r14 + r8 * 4]
    DIGITS zmm0, mm9, zmm28
    DIGITS zmm1, mm10, zmm27
    DIGITS zmm2, mm11, zmm27
    vpermt2b zmm0, zmm26, zmm1
    vpermb zmm0{k4}, zmm25, zmm2
    kmovb ecx, k2
    pdep ecx, ecx, [leading_line]
    or ecx, 0x7FBF9FCF
    kmovd k2, ecx
    vpcompressb ymm0{k2}{z}, ymm0
    vmovdqu [OUT], ymm0
    popcnt ecx, ecx
    add OUT, rcx
.line_next:
    inc r8d
    cmp r8d, ebp
    jb .line
    pop rbp
    pop rbx
    ret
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
    jmp .tagged

travel:
    push rsi
    push r11
    mov [T + TC.save + 24], eax
    mov [T + TC.save + 28], edx
    cmp dword [T + TC.save], 0
    jne .move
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
    cmp rcx, [retract_least2]
    jb .move
    TEXT text_retract
    mov dword [T + TC.save], 1
.move:
    vmovd xmm3, eax
    vpinsrd xmm3, xmm3, edx, 1
    vpshufd xmm3, xmm3, 0x50
    vpcmpud k2, xmm3, xmm24, 5
    vpbroadcastd zmm0{k5}{z}, eax
    vpbroadcastd zmm1{k5}{z}, edx
    DIGITS zmm0, mm9, zmm28
    DIGITS zmm1, mm10, zmm27
    vpermt2b zmm0, zmm23, zmm1
    kmovb ecx, k2
    and ecx, 15
    pdep ecx, ecx, [leading_line]
    or ecx, 0x000F9FCF
    kmovd k2, ecx
    vpcompressb ymm0{k2}{z}, ymm0
    vmovdqu [OUT], ymm0
    popcnt ecx, ecx
    add OUT, rcx
    TEXT text_travel_speed
    cmp dword [T + TC.save], 0
    je .stay
    mov dword [T + TC.save], 0
    TEXT text_prime
.stay:
    pop r11
    pop rsi
    mov eax, [rsi + rbp * 4]
    mov [T + TC.save + 32], eax
    mov eax, [r11 + rbp * 4]
    mov [T + TC.save + 36], eax
    ret

phase_paths:
    mov rax, [free_buffers]
    test rax, rax
    jz .full
    tzcnt rcx, rax
    lock btr qword [free_buffers], rcx
    jnc phase_paths
    mov [T + TC.buffer], ecx
    mov eax, 1
    lock xadd [next_path], eax
    cmp eax, [nlayers]
    jae .done
    mov [T + TC.layer], eax
    call path_layer
    mov edi, [T + TC.buffer]
    imul rdi, rdi, OUT_BYTES
    add rdi, [out_buffers]
    push rdi
    call emit_layer
    pop rsi
    sub rdi, rsi
    mov eax, [T + TC.layer]
    mov ecx, [T + TC.buffer]
    mov rdx, [layer_buffer]
    mov [rdx + rax * 8], rcx
    mov rdx, [layer_bytes]
    mov [rdx + rax * 8], rdi
    call drain
    jmp phase_paths
.full:
    lock inc dword [full_waiters]
    mov ebx, [write_gen]
    cmp qword [free_buffers], 0
    jne .retry
    mov edx, ebx
    lea rdi, [write_gen]
    call futex_wait
.retry:
    lock dec dword [full_waiters]
    jmp phase_paths
.done:
    mov ecx, [T + TC.buffer]
    lock bts qword [free_buffers], rcx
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
    lea r12, [T + SCRATCH]
    xor r13d, r13d
    xor r14d, r14d
    xor ebp, ebp
.gather:
    cmp ebx, [nlayers]
    jae .gathered
    mov rdx, [layer_bytes]
    mov rdx, [rdx + rbx * 8]
    test rdx, rdx
    jz .gathered
    mov rcx, [layer_buffer]
    mov ecx, [rcx + rbx * 8]
    bts r14, rcx
    imul rcx, rcx, OUT_BYTES
    add rcx, [out_buffers]
    mov [r12], rcx
    mov [r12 + 8], rdx
    add r12, 16
    add rbp, rdx
    inc ebx
    inc r13d
    cmp r13d, 32
    jb .gather
.gathered:
    test r13d, r13d
    jz .unlock
    mov edi, [out_fd]
    lea rsi, [T + SCRATCH]
    mov edx, r13d
    mov eax, SYS_writev
    syscall
    cmp rax, rbp
    jne .partial
.written:
    lock or [free_buffers], r14
    mov [write_next], ebx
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
    mov rdx, [layer_bytes]
    cmp qword [rdx + rbx * 8], 0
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
    mov rsi, OUT_BYTES * OUT_BUFFERS
    call map_pages
    mov [out_buffers], rax
    mov rdi, rax
    mov rsi, OUT_BYTES * OUT_BUFFERS
    mov edx, MADV_NOHUGEPAGE
    mov eax, SYS_madvise
    syscall
    mov rdi, [out_buffers]
    lea rsi, [text_head]
    mov ecx, text_head_len
    rep movsb
    mov eax, [nlayers]
    call put_uint
    lea rsi, [text_start]
    mov ecx, text_start_len
    rep movsb
    mov rsi, [out_buffers]
    mov rdx, rdi
    sub rdx, rsi
    jmp write_out
.failed:
    FAIL "panasm: cannot open the output file"

%ifdef STATS
print_stats:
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
    lea rsi, [text_end]
    mov ecx, text_end_len
    rep movsb
    vxorpd xmm0, xmm0, xmm0
    mov ecx, [nlayers]
    mov rsi, [layer_filament]
.sum:
    vaddsd xmm0, xmm0, [rsi + rcx * 8 - 8]
    dec ecx
    jnz .sum
    vxorpd xmm1, xmm1, xmm1
    vucomisd xmm0, xmm1
    ja .printed
    FAIL "panasm: nothing in this model is thick enough to print"
.printed:
    vmulsd xmm0, xmm0, [per_hundred]
    vcvtsd2usi eax, xmm0
    call put_fixed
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
    VALUE set_first, arg_height
    VALUE set_walls, arg_walls
    VALUE set_top, arg_top
    VALUE set_bottom, arg_bottom
    VALUE set_infill, arg_infill
    SETTING set_area
    vmovsd xmm0, [arg_bed]
    vcvtsd2si r12d, xmm0
    mov dword [rdi], '0x0,'
    add rdi, 4
    mov eax, r12d
    call put_uint
    mov dword [rdi], 'x0,'
    add rdi, 3
    mov eax, r12d
    call put_uint
    mov byte [rdi], 'x'
    inc rdi
    mov eax, r12d
    call put_uint
    mov dword [rdi], ',0x'
    add rdi, 3
    mov eax, r12d
    call put_uint
    SETTING set_rest
    mov rsi, [out_buffers]
    mov rdx, rdi
    sub rdx, rsi
    jmp write_out
