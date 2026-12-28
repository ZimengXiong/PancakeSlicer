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
    cmp dword [height_um], 267
    jb .standard
    cmp dword [supports], 0
    jne .thick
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
