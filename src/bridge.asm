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
    xor r13d, r13d
    xor edx, edx
.score:
    mov rsi, [rax]
    test rsi, rsi
    jz .next
    inc edx
    and rsi, [rax + r14]
    and rsi, [rax + r14 * 2]
    mov rdi, rsi
    shr rdi, 1
    and rdi, rsi
    mov rsi, rdi
    shr rdi, 2
    and rdi, rsi
    popcnt rdi, rdi
    add r13d, edi
    cmp r13d, 12
    jae .large
.next:
    add rax, 8
    sub rcx, 8
    jnz .score
    test edx, edx
    jz .done
.large:
    mov dword [T + TC.grounded], 0
.done:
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
    mov qword [T + LEN + rbx * 8], 0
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
    cmp rax, [T + LEN + rcx * 8]
    jle .skip
    mov [T + LEN + rcx * 8], rax
    mov [T + RAW_X + rcx * 4], edx
.skip:
    test ecx, ecx
    jnz .loop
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
    ja .path
.wall:
    cmp dword [T + PA_W + rbx * 4 - 4], 0
    je .path
    mov esi, [T + PA_S + rbx * 4 - 4]
    mov ebp, [T + PA_C + rbx * 4 - 4]
    add ebp, esi
    mov rdi, [T + TC.save + 160]
    mov dword [T + TC.save + 168], 0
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
    cmp eax, 1
    adc dword [T + TC.save + 168], 0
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
    cmp dword [T + TC.save + 168], 0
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
.done:
    ret
