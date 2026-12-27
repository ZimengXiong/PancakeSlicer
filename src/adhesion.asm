adhesion:
    cmp dword [T + TC.layer], 0
    jne .done
    mov eax, [skirt_count]
    add eax, [brim_count]
    mov [T + TC.brims], eax
.loop:
    mov eax, [T + TC.brims]
    test eax, eax
    jz .done
    mov ecx, ROLE_BRIM
    cmp eax, [brim_count]
    jbe .offset
    mov ecx, ROLE_SKIRT
.offset:
    mov [T + TC.save + 152], ecx
    dec dword [T + TC.brims]
    vcvtsi2sd xmm0, xmm0, eax
    vsubsd xmm0, xmm0, [half]
    vmovsd xmm1, [width_inner]
    vsubsd xmm1, xmm1, [first_loss]
    vmulsd xmm0, xmm0, xmm1
    cmp ecx, ROLE_SKIRT
    jne .brim
    vaddsd xmm0, xmm0, [skirt_gap]
.brim:
    vmulsd xmm0, xmm0, [units]
    mov rax, [layers]
    vmovsd xmm1, [rax + LAYER.grow]
    vsubsd xmm0, xmm1, xmm0
    mov dword [T + TC.track], 0
    mov dword [T + TC.lazy], 0
    PARAM eps, wall_eps
    PARAM eps2, wall_eps2
    PARAM min_area, wall_area
    mov rsi, [layers]
    cmp dword [rsi + SET.nc], 0
    je .done
    lea rdi, [T + TC.setN0]
    call offset
    call clip_adhesion
    jmp .loop
.done:
    ret

clip_adhesion:
    lea r8, [T + N0_X]
    lea r9, [T + N0_Y]
    vmovsd xmm0, [width_inner]
    vmulsd xmm0, xmm0, [units]
    vmulsd xmm0, xmm0, [half]
    vcvtsd2si r14d, xmm0
    mov r10d, [bed_limit]
    mov r11d, [bed_limit + 4]
    sub r10d, r14d
    sub r11d, r14d
    vmovddup xmm6, [cell_inv]
    vmovq xmm7, [raster_x]
    xor ebx, ebx
.contour:
    cmp ebx, [T + TC.setN0 + SET.nc]
    jae .done
    mov r12d, [T + N0_CS + rbx * 4]
    mov r13d, [T + N0_CN + rbx * 4]
    add r13d, r12d
    inc ebx
    mov ecx, r12d
    xor edi, edi
.area:
    movsxd rax, dword [r8 + rcx * 4]
    movsxd rdx, dword [r9 + rcx * 4 + 4]
    imul rax, rdx
    add rdi, rax
    movsxd rax, dword [r9 + rcx * 4]
    movsxd rdx, dword [r8 + rcx * 4 + 4]
    imul rax, rdx
    sub rdi, rax
    inc ecx
    cmp ecx, r13d
    jb .area
    test rdi, rdi
    jle .contour
    mov ebp, [T + TC.npoint]
    LOADPT xmm0, r8, r9, r12
.edge:
    inc r12d
    LOADPT xmm1, r8, r9, r12
    vsubpd xmm2, xmm1, xmm0
    vandpd xmm3, xmm2, [abs_mask]
    vunpckhpd xmm4, xmm3, xmm3
    vmaxsd xmm3, xmm3, xmm4
    vmulsd xmm3, xmm3, [clip_inv]
    vcvttsd2si ecx, xmm3
    inc ecx
    vcvtsi2sd xmm3, xmm3, ecx
    vmovddup xmm3, xmm3
    vdivpd xmm2, xmm2, xmm3
    inc ecx
.point:
    vcvtpd2dq xmm3, xmm0
    vmovd eax, xmm3
    vpextrd edx, xmm3, 1
    cmp eax, r14d
    jl .outside
    cmp edx, r14d
    jl .outside
    cmp eax, r10d
    jg .outside
    cmp edx, r11d
    jg .outside
    cmp dword [supports], 0
    je .inside
    vmulpd xmm4, xmm0, xmm6
    vcvtpd2dq xmm4, xmm4
    vpsubd xmm4, xmm4, xmm7
    vmovd edi, xmm4
    vpextrd esi, xmm4, 1
    cmp esi, [raster_rows]
    jae .inside
    imul esi, [raster_stride]
    mov eax, [raster_stride]
    shl eax, 3
    cmp edi, eax
    jae .inside
    mov rax, [support_grid]
    mov rdx, [low_grid]
    add rax, rsi
    add rdx, rsi
    sub edi, 2
    mov esi, [raster_stride]
    sub rax, rsi
    sub rax, rsi
    sub rdx, rsi
    sub rdx, rsi
    push rcx
    mov ecx, 5
.test:
    push rdi
    push rcx
    mov ecx, 5
.sample:
    bt [rax], edi
    jc .blocked
    bt [rdx], edi
    jc .blocked
    inc edi
    dec ecx
    jnz .sample
    pop rcx
    pop rdi
    add rax, rsi
    add rdx, rsi
    dec ecx
    jnz .test
    pop rcx
.inside:
    cmp ebp, [T + TC.npoint]
    je .store
    cmp ecx, 1
    jne .advance
.store:
    call .append
    jmp .advance
.blocked:
    pop rcx
    pop rdi
    pop rcx
.outside:
    cmp ebp, [T + TC.npoint]
    je .advance
    vsubpd xmm3, xmm0, xmm2
    vcvtpd2dq xmm3, xmm3
    call .append
    call .flush
.advance:
    vaddpd xmm0, xmm0, xmm2
    dec ecx
    jnz .point
    vmovapd xmm0, xmm1
    cmp r12d, r13d
    jb .edge
    call .flush
    jmp .contour
.append:
    cmp ebp, POINTS - 32
    ja too_complex
    vmovd [T + PV_X + rbp * 4], xmm3
    vpextrd [T + PV_Y + rbp * 4], xmm3, 1
    inc ebp
    ret
.flush:
    mov esi, [T + TC.npoint]
    mov edx, ebp
    sub edx, esi
    cmp edx, 2
    ja .keep
    jb .reset
    mov eax, [T + PV_X + rsi * 4]
    sub eax, [T + PV_X + rsi * 4 + 4]
    movsxd rax, eax
    imul rax, rax
    mov edi, [T + PV_Y + rsi * 4]
    sub edi, [T + PV_Y + rsi * 4 + 4]
    movsxd rdi, edi
    imul rdi, rdi
    add rax, rdi
    cmp rax, 1600000000
    jb .reset
.keep:
    push rcx
    vmovapd xmm5, xmm0
    mov ecx, [T + TC.save + 152]
    vcvtsd2ss xmm0, xmm0, [width_inner]
    call add_path
    vmovapd xmm0, xmm5
    pop rcx
.reset:
    mov ebp, [T + TC.npoint]
.done:
    ret
