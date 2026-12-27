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
    mov r10d, ROLE_OVERHANG
    mov r11d, 2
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
