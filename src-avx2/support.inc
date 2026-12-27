%macro BOX 2
    vmovdqu ymm0, [%1]
    vmovdqu ymm1, [%1 - 8]
    vmovdqu ymm2, [%1 + 8]
    mov rax, %1
    mov rcx, %1
%rep %2
    add rax, r14
    sub rcx, r14
    vpor ymm0, ymm0, [rax]
    vpor ymm1, ymm1, [rax - 8]
    vpor ymm2, ymm2, [rax + 8]
    vpor ymm0, ymm0, [rcx]
    vpor ymm1, ymm1, [rcx - 8]
    vpor ymm2, ymm2, [rcx + 8]
%endrep
    vmovdqa ymm10, ymm0
%assign distance 1
%rep %2
    vpsllq ymm11, ymm0, distance
    vpsrlq ymm12, ymm1, 64-distance
    vpor ymm10, ymm10, ymm11
    vpor ymm10, ymm10, ymm12
    vpsrlq ymm11, ymm0, distance
    vpsllq ymm12, ymm2, 64-distance
    vpor ymm10, ymm10, ymm11
    vpor ymm10, ymm10, ymm12
%assign distance distance+1
%endrep
%endmacro

phase_need:
    mov eax, 1
    lock xadd [next_need], eax
    inc eax
    cmp eax, [nlayers]
    jae .done
    mov [T + TC.layer], eax
    imul ecx, eax, LAYER_BYTES
    call need_layer
    jmp phase_need
.done:
    ret

need_layer:
    mov r14d, [raster_stride]
    mov r13, [raster_size]
    mov eax, [T + TC.layer]
    call need_map
    mov [T + TC.map], rdi
    imul ecx, eax, LAYER_BYTES
    add rcx, [layers]
    mov r11, [rcx + LAYER.raster]
    mov rsi, [rcx - LAYER_BYTES + LAYER.raster]
    xor ebx, ebx
    xor r10d, r10d
    mov r12d, [gap_steps]
    cmp r12d, 1
    je .loop_std
    imul rdx, r13, -4
    add rdx, [model_grid]
    cmp eax, r12d
    jb .fine
    imul edx, r12d, LAYER_BYTES
    sub rcx, rdx
    mov rdx, [rcx + LAYER.raster]
.fine:
    vmovdqu ymm4, [r11 + rbx]
    vptest ymm4, ymm4
    jz .fine_skip
    BOX rdx, 1
    vpor ymm10, ymm10, [rsi]
    vpandn ymm3, ymm10, ymm4
    vptest ymm3, ymm3
    jz .fine_skip
    vmovdqu [rdi + rbx], ymm3
    mov [T + NEED_LIST + r10 * 4], ebx
    inc r10d
.fine_skip:
    add rdx, 32
    add rsi, 32
    add rbx, 32
    cmp rbx, r13
    jb .fine
    jmp .layer_done
.loop_std:
    cmp dword [height_um], 300
    jae .thick
.standard:
    vmovdqu ymm4, [r11 + rbx]
    vptest ymm4, ymm4
    jz .std_skip
    BOX rsi, 1
    vpandn ymm3, ymm10, ymm4
    vptest ymm3, ymm3
    jz .std_skip
    vmovdqu [rdi + rbx], ymm3
    mov [T + NEED_LIST + r10 * 4], ebx
    inc r10d
.std_skip:
    add rsi, 32
    add rbx, 32
    cmp rbx, r13
    jb .standard
    jmp .layer_done
.thick:
    vmovdqu ymm4, [r11 + rbx]
    vptest ymm4, ymm4
    jz .thick_skip
    BOX rsi, 2
    vpandn ymm3, ymm10, ymm4
    vptest ymm3, ymm3
    jz .thick_skip
    vmovdqu [rdi + rbx], ymm3
    mov [T + NEED_LIST + r10 * 4], ebx
    inc r10d
.thick_skip:
    add rsi, 32
    add rbx, 32
    cmp rbx, r13
    jb .thick
.layer_done:
    mov [T + TC.needs], r10d
    jmp record_bridge_need

phase_columns:
    mov r14d, [raster_stride]
    mov r13, [raster_size]
    mov r12d, [gap_steps]
    imul r12, r13
.claim:
    mov eax, 32
    lock xadd [next_column], eax
    cmp rax, r13
    jae .done
    mov rbx, rax
    mov ebp, [nlayers]
    mov rax, rbp
    imul rax, r13
    add rax, rbx
    mov rsi, [model_grid]
    add rsi, rax
    mov rdi, [need_grid]
    add rdi, rax
    add rdi, r12
    mov rdx, [support_grid]
    add rdx, rax
    vpxor ymm5, ymm5, ymm5
.down:
    sub rsi, r13
    sub rdx, r13
    mov r11, rdi
    call box_5
    vmovdqa ymm6, ymm10
    vpor ymm5, ymm5, ymm10
    sub rdi, r13
    vptest ymm5, ymm5
    jz .next
    call exclude_model
    vpandn ymm5, ymm10, ymm5
    mov r8, rsi
    mov r9, rsi
    mov r10d, [gap_steps]
.gap:
    add r8, r13
    sub r9, r13
    mov r11, r8
    call box_2
    vpandn ymm5, ymm10, ymm5
    cmp dword [gap_steps], 1
    jne .fullgap
    mov r11, r9
    call box_2
    vpandn ymm10, ymm6, ymm10
    vpandn ymm5, ymm10, ymm5
    jmp .tight
.fullgap:
    mov r11, r9
    call box_2
    vpandn ymm5, ymm10, ymm5
.tight:
    dec r10d
    jnz .gap
    vmovdqu [rdx], ymm5
.next:
    dec ebp
    jnz .down
    mov rdi, [need_grid]
    add rdi, rbx
    add rdi, r13
    mov r11, rdi
    call box_2
    vmovdqa ymm4, ymm10
    call exclude_model
    vpandn ymm4, ymm10, ymm4
    vpandn ymm5, ymm4, ymm5
    vmovdqu [rdx], ymm5
    mov rax, [low_grid]
    vmovdqu [rax + rbx], ymm4
    jmp .claim
.done:
    ret

ground_columns:
    cmp dword [supports], 0
    je .done
    mov r14d, [raster_stride]
    mov r13, [raster_size]
    mov rsi, [support_grid]
    mov rdi, [model_grid]
    mov eax, [gap_steps]
    imul rax, r13
    sub rdi, rax
    mov ebp, [nlayers]
    dec ebp
    jz .done
.layer:
    mov rbx, r13
.up:
    vmovdqu ymm5, [rsi + r13]
    vptest ymm5, ymm5
    jz .next
    mov r11, rsi
    call box_1
    vmovdqa ymm6, ymm10
    mov r11, rdi
    call box_1
    vpor ymm10, ymm10, ymm6
    mov eax, [gap_steps]
    imul rax, r13
    vpor ymm10, ymm10, [rdi + rax]
    vpand ymm5, ymm5, ymm10
    vmovdqu [rsi + r13], ymm5
.next:
    add rsi, 32
    add rdi, 32
    sub rbx, 32
    jnz .up
    dec ebp
    jnz .layer
.done:
    ret
