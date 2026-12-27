bridge_axis:
    mov eax, [T + TC.layer]
    mov edx, eax
    and edx, 1
    mov [T + TC.direction], edx
    mov dword [T + TC.grounded], 1
    test eax, eax
    jz .done
    mov r14d, [raster_stride]
    mov rcx, [raster_size]
    imul rax, rcx
    add rax, [need_grid]
    mov [T + TC.map], rax
    mov rdi, rax
    sub rdi, r14
    xor ebx, ebx
    xor ebp, ebp
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r13d, r13d
.score:
    mov rdx, [rax]
    test rdx, rdx
    jz .next
    popcnt rsi, rdx
    add r10d, esi
    mov r11, [rax + r14 * 2]
    and r11, [rdi]
    and r11, [rax + r14]
    and r11, [rdi - 0]
    and r11, rdx
    mov r12, r11
    shr r12, 1
    and r11, r12
    mov r12, r11
    shr r12, 2
    and r11, r12
    popcnt r11, r11
    add r13d, r11d
    mov rsi, [rax - 8]
    mov r11, rdx
    shld r11, rsi, 1
    andn r11, r11, rdx
    popcnt r11, r11
    add ebx, r11d
    mov rsi, [rdi]
    andn r11, rsi, rdx
    popcnt r11, r11
    add ebp, r11d
    mov r11, [rdi - 8]
    mov r12, rsi
    shld r12, r11, 1
    andn r12, r12, rdx
    popcnt r12, r12
    add r8d, r12d
    mov r11, [rdi + 8]
    shrd rsi, r11, 1
    andn rsi, rsi, rdx
    popcnt rsi, rsi
    add r9d, esi
.next:
    add rax, 8
    add rdi, 8
    sub rcx, 8
    jnz .score
    test r10d, r10d
    jz .done
    mov dword [T + TC.grounded], 0
    cmp r13d, 12
    jb .done
    xor eax, eax
    cmp r9d, r8d
    seta al
    cmova r8d, r9d
    imul r8d, r8d, 100
    imul ebx, ebx, 141
    imul ebp, ebp, 141
    mov edx, 2
    cmp ebx, r8d
    cmova eax, edx
    cmova r8d, ebx
    inc edx
    cmp ebp, r8d
    cmova eax, edx
    mov [T + TC.direction], eax
.done:
    ret

mark_overhangs:
    cmp dword [T + TC.grounded], 0
    jne .done
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    vmovddup xmm6, [cell_inv]
    vmovq xmm7, [raster_x]
    mov rdi, [T + TC.map]
    mov r14d, [raster_stride]
    lea r12d, [r14 * 8]
    mov rax, rdi
    sub rax, [need_grid]
    add rax, [model_grid]
    sub rax, [raster_size]
    mov [T + TC.save + 160], rax
    xor ebx, ebx
.path:
    cmp ebx, [T + TC.npath]
    jae .done
    mov eax, [T + PA_R + rbx * 4]
    inc ebx
    cmp eax, ROLE_INNER
    jbe .wall
    cmp eax, ROLE_BOTTOM
    jb .path
    cmp eax, ROLE_TOP
    ja .path
    mov r10d, ROLE_BRIDGE
    mov r11d, 6
    jmp .walk
.wall:
    cmp dword [T + PA_W + rbx * 4 - 4], 0
    je .path
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + PA_C + rbx * 4 - 4]
    add ebp, esi
    mov rdi, [T + TC.save + 160]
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
    vhaddpd xmm3, xmm3, xmm3
    vsqrtsd xmm3, xmm3, xmm3
    vcvttsd2si ecx, xmm3
    inc ecx
    lea eax, [rcx + r10]
    cmp eax, SLOTS - 32
    ja too_complex
    vcvtsi2sd xmm3, xmm3, ecx
    vmovddup xmm3, xmm3
    vdivpd xmm2, xmm2, xmm3
    vmulpd xmm4, xmm2, [half]
.sample:
    vaddpd xmm3, xmm0, xmm4
    vcvttpd2dq xmm3, xmm3
    vpsubd xmm3, xmm3, xmm7
    vmovd eax, xmm3
    vpextrd edx, xmm3, 1
    imul edx, r12d
    add edx, eax
    xor eax, eax
    bt [rdi], edx
    jc .backed
    lea r13d, [rdx + 1]
    bt [rdi], r13d
    jc .backed
    add r13d, r12d
    bt [rdi], r13d
    jc .backed
    dec r13d
    bt [rdi], r13d
    jc .backed
.air:
    mov eax, edx
.backed:
    or r11d, eax
    mov [T + RAW_SRC + r10 * 4], eax
    mov [T + RAW_X + r10 * 4], esi
    vaddpd xmm0, xmm0, xmm2
    inc r10d
    dec ecx
    jnz .sample
    vmovapd xmm0, xmm1
    lea eax, [rsi + 1]
    cmp eax, ebp
    jb .sample_edge
    mov rdi, [T + TC.map]
    test r11d, r11d
    jz .path
    lea r13, [T + FLAG + 16]
    push rdi
    lea rdi, [r13 - 16]
    lea ecx, [r10 + 32]
    xor eax, eax
    rep stosb
    pop rdi
    xor ecx, ecx
    mov edx, [T + RAW_SRC + r10 * 4 - 4]
.pair:
    mov eax, [T + RAW_SRC + rcx * 4]
    test eax, eax
    jz .next_pair
    test edx, edx
    jz .next_pair
    cmp eax, edx
    je .next_pair
    mov qword [r13 + rcx - 6], -1
    mov dword [r13 + rcx + 2], -1
.next_pair:
    mov edx, eax
    inc ecx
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
    mov dword [T + RAW_X + r10 * 4], -1
    mov eax, [r8 + rsi * 4]
    mov [r8 + rbp * 4], eax
    mov eax, [r9 + rsi * 4]
    mov [r9 + rbp * 4], eax
.group:
    mov esi, [T + RAW_X + rcx * 4]
    mov edx, ecx
.count:
    inc edx
    cmp esi, [T + RAW_X + rdx * 4]
    je .count
    mov eax, edx
    sub eax, ecx
    vcvtsi2sd xmm0, xmm0, eax
    vmovddup xmm0, xmm0
    LOADPT xmm1, r8, r9, rsi
    dec esi
    LOADPT xmm2, r8, r9, rsi
    inc esi
    vsubpd xmm3, xmm1, xmm2
    vdivpd xmm3, xmm3, xmm0
    mov eax, ecx
    push rax
.part:
    mov al, [r13 + rcx]
    inc ecx
    cmp ecx, edx
    je .vertex
    cmp al, [r13 + rcx]
    je .part
    mov eax, ecx
    sub eax, [rsp]
    vcvtsi2sd xmm0, xmm0, eax
    vmovddup xmm0, xmm0
    vfmadd213pd xmm0, xmm3, xmm2
    jmp .store
.vertex:
    vmovapd xmm0, xmm1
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
    vcvtpd2dq xmm0, xmm0
    vmovd [r8 + rbp * 4], xmm0
    vpextrd [r9 + rbp * 4], xmm0, 1
    cmp ecx, edx
    jb .part
    pop rax
    cmp ecx, r10d
    jb .group
    inc ebp
    mov [T + TC.npoint], ebp
    sub ebp, r11d
    mov [T + PA_S + rbx * 4 - 4], r11d
    mov [T + PA_C + rbx * 4 - 4], ebp
    mov byte [T + PA_SPLIT + rbx - 1], 1
    jmp .path
.walk:
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + PA_C + rbx * 4 - 4]
    add ebp, esi
    LOADPT xmm0, r8, r9, rsi
    vmulpd xmm0, xmm0, xmm6
.edge:
    inc esi
    LOADPT xmm1, r8, r9, rsi
    vmulpd xmm1, xmm1, xmm6
    vsubpd xmm2, xmm1, xmm0
    vandpd xmm3, xmm2, [abs_mask]
    vunpckhpd xmm4, xmm3, xmm3
    vmaxsd xmm3, xmm3, xmm4
    vcvttsd2si ecx, xmm3
    inc ecx
    vcvtsi2sd xmm3, xmm3, ecx
    vmovddup xmm3, xmm3
    vdivpd xmm2, xmm2, xmm3
.point:
    vcvtpd2dq xmm3, xmm0
    vpsubd xmm3, xmm3, xmm7
    vmovd eax, xmm3
    vpextrd edx, xmm3, 1
    cmp eax, r12d
    jae .skip
    cmp edx, [raster_rows]
    jae .skip
    imul edx, r14d
    bt [rdi + rdx], eax
    jnc .skip
    dec r11d
    jz .found
.skip:
    vaddpd xmm0, xmm0, xmm2
    dec ecx
    jnz .point
    vmovapd xmm0, xmm1
    lea eax, [rsi + 1]
    cmp eax, ebp
    jb .edge
    jmp .path
.found:
    mov [T + PA_R + rbx * 4 - 4], r10d
    jmp .path
.done:
    ret
