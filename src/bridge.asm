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

mark_overhangs:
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
    je .path
    add dl, 2
    mov [T + PA_SPLIT + rbx - 1], dl
    jmp .path
.done:
    ret
