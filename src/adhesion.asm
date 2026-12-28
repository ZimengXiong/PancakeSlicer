adhesion:
    cmp dword [T + TC.layer], 0
    jne .done
    mov eax, [skirt_count]
    add eax, [brim_count]
    mov [T + TC.brims], eax
    test eax, eax
    jz .done
    lea rdi, [T + BRIM_MAP]
    mov ecx, 4096 * 4096 / 64 + 2048
    xor eax, eax
    rep stosq
    mov dword [T + TC.save + 160], 0
    mov dword [T + TC.save + 164], 0
    mov rsi, [layers]
    lea rdi, [T + TC.setN0]
.loop:
    cmp dword [rsi + SET.nc], 0
    je .done
    mov ecx, ROLE_BRIM
    vmovsd xmm0, [width_inner]
    vsubsd xmm0, xmm0, [first_loss]
    mov eax, [T + TC.save + 160]
    test eax, eax
    jnz .outer
    vmulsd xmm0, xmm0, [half]
.outer:
    cmp eax, [brim_count]
    jb .offset
    mov ecx, ROLE_SKIRT
    jne .offset
    vaddsd xmm0, xmm0, [skirt_gap]
.offset:
    mov [T + TC.save + 152], ecx
    vmulsd xmm0, xmm0, [units]
    vxorpd xmm0, xmm0, [sign_both]
    test eax, eax
    jnz .ready
    vaddsd xmm0, xmm0, [rsi + LAYER.grow]
.ready:
    mov dword [T + TC.track], 0
    mov dword [T + TC.lazy], 0
    PARAM eps, wall_eps
    PARAM eps2, wall_eps2
    PARAM min_area, wall_area
    call offset
    call clip_adhesion
    inc dword [T + TC.save + 160]
    dec dword [T + TC.brims]
    jz .done
    mov rsi, [T + TC.dst]
    lea rdi, [T + TC.setN0]
    lea rax, [T + TC.setN1]
    cmp rdi, rsi
    cmove rdi, rax
    jmp .loop
.done:
    ret

clip_adhesion:
    mov rax, [T + TC.dst]
    mov r8, [rax + SET.x]
    mov r9, [rax + SET.y]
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
    mov rax, [T + TC.dst]
    cmp ebx, [rax + SET.nc]
    jae .done
    mov rdi, [rax + SET.cs]
    mov r12d, [rdi + rbx * 4]
    mov rdi, [rax + SET.cn]
    mov r13d, [rdi + rbx * 4]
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
    mov rax, [T + TC.posts]
    mov rdx, [low_grid]
    add rax, rsi
    add rdx, rsi
    sub edi, [rib_clearance]
    mov esi, [raster_stride]
    push rcx
    mov ecx, [rib_clearance]
    imul ecx, esi
    sub rax, rcx
    sub rdx, rcx
    mov ecx, [rib_clearance]
    lea ecx, [rcx * 2 + 1]
.test:
    push rdi
    push rcx
    mov ecx, [rib_clearance]
    lea ecx, [rcx * 2 + 1]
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
    cmp dword [T + TC.save + 152], ROLE_BRIM
    jne .accepted
    vmovddup xmm4, [clip_inv]
    vmulpd xmm4, xmm4, xmm0
    vcvtpd2dq xmm4, xmm4
    vmovd eax, xmm4
    vpextrd edi, xmm4, 1
    shl edi, 12
    add edi, eax
    mov eax, [T + TC.save + 164]
    cmp eax, POINTS
    jae too_complex
    mov [T + UMX + rax * 4], edi
    inc dword [T + TC.save + 164]
.accepted:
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
    push rdx
    mov ecx, [T + TC.save + 164]
    test ecx, ecx
    jz .attach
    cmp dword [T + TC.save + 160], 0
    je .mark
.probe:
    dec ecx
    mov eax, [T + UMX + rcx * 4]
    bt [T + BRIM_MAP + 8192], eax
    jc .mark
    test ecx, ecx
    jnz .probe
    pop rdx
    pop rcx
    jmp .reset
.mark:
    push rsi
    push rbx
    push rbp
    mov esi, [T + TC.save + 164]
    lea eax, [r14 * 2 + 5000]
    xor edx, edx
    mov ecx, 10000
    div ecx
    imul edi, eax, 4097
    lea ebx, [rax * 2 + 1]
    mov edx, 1
    shlx edx, edx, ebx
    dec edx
.sample_mark:
    mov eax, [T + UMX + rsi * 4 - 4]
    sub eax, edi
    mov ecx, eax
    and ecx, 7
    shlx ebp, edx, ecx
    sar eax, 3
    cdqe
    lea rax, [T + rax + BRIM_MAP + 8192]
    mov ecx, ebx
.mark_row:
    or [rax], ebp
    add rax, 512
    dec ecx
    jnz .mark_row
    dec esi
    jnz .sample_mark
    pop rbp
    pop rbx
    pop rsi
.attach:
    pop rdx
    vmovapd xmm5, xmm0
    mov ecx, [T + TC.save + 152]
    vcvtsd2ss xmm0, xmm0, [width_inner]
    call add_path
    vmovapd xmm0, xmm5
    pop rcx
.reset:
    mov dword [T + TC.save + 164], 0
    mov ebp, [T + TC.npoint]
.done:
    ret
