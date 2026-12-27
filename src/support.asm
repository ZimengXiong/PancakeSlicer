plan_raster:
    vmovupd xmm0, [model_size]
    vmovupd xmm1, [bed_x]
    vsubpd xmm1, xmm1, xmm0
    vmulpd xmm1, xmm1, [half]
    vmovddup xmm2, [five]
    vmulpd xmm1, xmm1, xmm2
    vmulpd xmm0, xmm0, xmm2
    vcvtpd2dq xmm1, xmm1
    vcvtpd2dq xmm0, xmm0
    vmovd eax, xmm1
    sub eax, 16
    mov [raster_x], eax
    vpextrd eax, xmm1, 1
    sub eax, 16
    mov [raster_y], eax
    vmovd eax, xmm0
    add eax, 32 + 63
    shr eax, 6
    shl eax, 3
    mov [raster_stride], eax
    vpextrd edx, xmm0, 1
    add edx, 32
    mov [raster_rows], edx
    imul eax, edx
    add eax, 63
    and eax, -64
    mov [raster_size], rax
    mov ecx, [nlayers]
    add ecx, 16
    imul rcx, rax
    lea rsi, [rcx * 2]
    cmp dword [supports], 0
    je .alloc
    add rsi, rcx
    add rsi, rax
    add rsi, 8192
.alloc:
    mov rbx, rcx
    call map_pages
    mov rdx, [raster_size]
    lea rax, [rax + rdx * 8]
    mov [model_grid], rax
    add rax, rbx
    mov [need_grid], rax
    add rax, rbx
    mov [support_grid], rax
    lea rax, [rax + rbx + 4096]
    mov rcx, [raster_size]
    shl rcx, 3
    sub rax, rcx
    mov [low_grid], rax
    mov eax, [height_um]
    shr eax, 1
    add eax, 200
    xor edx, edx
    div dword [height_um]
    mov [gap_steps], eax
    ret

rasterize:
    cmp dword [shell_only], 0
    je .solid
    call inner_walls
    mov dword [T + TC.nlines], 0
    jmp .grid
.solid:
    lea rsi, [T + TC.setN0]
    mov eax, 4
    call hatch
.grid:
    mov rdi, [raster_size]
    mov eax, [T + TC.layer]
    imul rdi, rax
    add rdi, [model_grid]
    mov r14d, [raster_stride]
    lea r12, [T + CROSS_SORT]
    lea r13, [T + LINE_FIRST]
    xor ebx, ebx
    vmovddup xmm6, [cell_inv]
    vmovq xmm7, [raster_x]
.row:
    cmp ebx, [T + TC.nlines]
    jae .edges
    mov ebp, [T + TC.jbase]
    add ebp, ebx
    sub ebp, [raster_y]
    cmp ebp, [raster_rows]
    jae .next
    imul ebp, r14d
    add rbp, rdi
    mov r8d, [r13 + rbx * 4]
    mov r9d, [r13 + rbx * 4 + 4]
.pair:
    lea eax, [r8 + 1]
    cmp eax, r9d
    jae .next
    vmovd xmm0, [r12 + r8 * 8 + 4]
    vpinsrd xmm0, xmm0, [r12 + r8 * 8 + 12], 1
    vcvtdq2pd xmm0, xmm0
    vmulpd xmm0, xmm0, xmm6
    vcvtpd2dq xmm0, xmm0
    vmovd eax, xmm0
    vpextrd edx, xmm0, 1
    sub eax, [raster_x]
    sub edx, [raster_x]
    add r8d, 2
    lea ecx, [r14 * 8]
    cmp edx, ecx
    jae .pair
    cmp eax, edx
    ja .pair
    mov ecx, eax
    shr eax, 6
    mov r10, -1
    shl r10, cl
    mov ecx, edx
    shr edx, 6
    not ecx
    mov r11, -1
    shr r11, cl
    cmp eax, edx
    je .same
    or [rbp + rax * 8], r10
.more:
    inc eax
    cmp eax, edx
    jae .end
    mov qword [rbp + rax * 8], -1
    jmp .more
.same:
    and r11, r10
.end:
    or [rbp + rdx * 8], r11
    jmp .pair
.next:
    inc ebx
    jmp .row
.edges:
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    xor ebx, ebx
    lea r12d, [r14 * 8]
.path:
    cmp ebx, [T + TC.npath]
    jae .done
    mov esi, [T + PA_S + rbx * 4]
    mov ebp, [T + PA_C + rbx * 4]
    add ebp, esi
    inc ebx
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
    inc ecx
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
    bts [rdi + rdx], eax
.skip:
    vaddpd xmm0, xmm0, xmm2
    dec ecx
    jnz .point
    vmovapd xmm0, xmm1
    lea eax, [rsi + 1]
    cmp eax, ebp
    jb .edge
    jmp .path
.done:
    ret

%ifdef AVX2
%include "src-avx2/support.inc"
%else
%macro WIDEN 3
    vpsllq zmm20, %1, %3
    vpsrlq zmm21, %2, 64 - %3
    vpternlogq zmm20, zmm21, %1, 0xfe
%endmacro

%macro BOX 2
    vmovdqu64 zmm0, [%1]
    vmovdqu64 zmm1, [%1 - 8]
    vmovdqu64 zmm2, [%1 + 8]
    mov rax, %1
    mov rcx, %1
%rep %2
    add rax, r14
    sub rcx, r14
    vporq zmm0, zmm0, [rax]
    vporq zmm1, zmm1, [rax - 8]
    vporq zmm2, zmm2, [rax + 8]
    vporq zmm0, zmm0, [rcx]
    vporq zmm1, zmm1, [rcx - 8]
    vporq zmm2, zmm2, [rcx + 8]
%endrep
    WIDEN zmm0, zmm1, 1
    vpsrlq zmm21, zmm0, 1
    vpsllq zmm22, zmm2, 63
    vpternlogq zmm20, zmm21, zmm22, 0xfe
%assign distance 2
%rep %2-1
    vpsllq zmm21, zmm0, distance
    vpsrlq zmm22, zmm1, 64-distance
    vpternlogq zmm20, zmm21, zmm22, 0xfe
    vpsrlq zmm21, zmm0, distance
    vpsllq zmm22, zmm2, 64-distance
    vpternlogq zmm20, zmm21, zmm22, 0xfe
%assign distance distance+1
%endrep
%endmacro

phase_need:
    mov r14d, [raster_stride]
    mov r13, [raster_size]
.claim:
    mov eax, 1
    lock xadd [next_need], eax
    inc eax
    cmp eax, [nlayers]
    jae .done
    imul rax, r13
    mov rsi, [model_grid]
    mov rdi, [need_grid]
    add rsi, rax
    add rdi, rax
    sub rsi, r13
    xor ebx, ebx
    mov r12d, [gap_steps]
    dec r12d
    jz .pitch
    imul r12, r13
    mov rdx, rsi
    sub rdx, r12
.fine:
    BOX rdx, 1
    vporq zmm20, zmm20, [rsi]
    add rdx, 64
    jmp .write
.pitch:
    cmp dword [height_um], 300
    jb .standard
    BOX rsi, 2
    jmp .write
.standard:
    BOX rsi, 1
.write:
    vpandnq zmm3, zmm20, [rsi + r13]
    vmovdqu64 [rdi + rbx], zmm3
    add rsi, 64
    add rbx, 64
    cmp rbx, r13
    jae .claim
    test r12, r12
    jnz .fine
    jmp .pitch
.done:
    ret

phase_columns:
    mov r14d, [raster_stride]
    mov r13, [raster_size]
    mov r12d, [gap_steps]
    imul r12, r13
.claim:
    mov eax, 64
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
    vpxorq zmm5, zmm5, zmm5
.down:
    sub rsi, r13
    sub rdx, r13
    BOX rdi, 3
    vmovdqa64 zmm6, zmm20
    vporq zmm5, zmm5, zmm20
    sub rdi, r13
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jz .next
    BOX rsi, 3
    vpandnq zmm5, zmm20, zmm5
    mov r8, rsi
    mov r9, rsi
    mov r10d, [gap_steps]
.gap:
    add r8, r13
    sub r9, r13
    BOX r8, 2
    vpandnq zmm5, zmm20, zmm5
    cmp dword [gap_steps], 1
    jne .fullgap
    BOX r9, 2
    vpandnq zmm20, zmm6, zmm20
    vpandnq zmm5, zmm20, zmm5
    jmp .tight
.fullgap:
    BOX r9, 2
    vpandnq zmm5, zmm20, zmm5
.tight:
    dec r10d
    jnz .gap
    vmovdqu64 [rdx], zmm5
.next:
    dec ebp
    jnz .down
    mov rdi, [need_grid]
    add rdi, rbx
    add rdi, r13
    BOX rdi, 2
    vmovdqa64 zmm4, zmm20
    BOX rsi, 3
    vpandnq zmm4, zmm20, zmm4
    vpandnq zmm5, zmm4, zmm5
    vmovdqu64 [rdx], zmm5
    mov rax, [low_grid]
    vmovdqu64 [rax + rbx], zmm4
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
    vmovdqu64 zmm5, [rsi + r13]
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jz .next
    BOX rsi, 1
    vmovdqa64 zmm6, zmm20
    BOX rdi, 1
    vporq zmm20, zmm20, zmm6
    mov eax, [gap_steps]
    imul rax, r13
    vporq zmm20, zmm20, [rdi + rax]
    vpandq zmm5, zmm5, zmm20
    vmovdqu64 [rsi + r13], zmm5
.next:
    add rsi, 64
    add rdi, 64
    sub rbx, 64
    jnz .up
    dec ebp
    jnz .layer
.done:
    ret
%endif

support_paths:
    cmp dword [supports], 0
    je .done
    mov eax, [T + TC.layer]
    mov r14, [raster_size]
    imul rax, r14
    add rax, [support_grid]
    mov r12, rax
    mov r13d, [raster_stride]
    mov dword [T + TC.light], 0
    cmp dword [T + TC.layer], 0
    jne .normal
    push r12
    mov r12, [low_grid]
    mov dword [T + TC.light], 1
    call .normal
    pop r12
    mov dword [T + TC.light], 0
.normal:
    mov rax, r12
    sub rax, [support_grid]
    sub rax, r14
    add rax, [model_grid]
    mov [T + TC.map], rax
    mov ecx, [raster_rows]
    mov [T + TC.rows], ecx
    mov dword [T + TC.turned], 0
    test dword [T + TC.layer], 1
    jz .along
    call cross_support
.along:
    xor ebp, ebp
.row:
    lea r8, [r12 + r13]
    mov r9, r12
    xor ebx, ebx
    xor r10d, r10d
.word:
    mov rax, [r9]
    test ebp, 1
    jz .regular
    mov rdx, r9
    sub rdx, r13
    mov rcx, [rdx]
    or rcx, [r9 + r13]
    andn rax, rcx, rax
.regular:
    mov r11d, ROLE_LOW
    cmp dword [T + TC.light], 0
    jne .scan
    cmp dword [T + TC.turned], 0
    jne .body
    mov rcx, [r9 + r14]
    and rcx, [r9 + r14 * 2]
    not rcx
    and rcx, rax
    mov r11d, ROLE_INTERFACE
    test rcx, rcx
    jnz .scan
.body:
    mov r11d, ROLE_SUPPORT
    cmp dword [T + TC.layer], 0
    je .scan
    test ebp, 3
    jz .scan
    mov rcx, r13
    shl rcx, 1
    mov rsi, r9
    sub rsi, rcx
    mov rdx, [rsi]
    and rdx, [r9 + rcx]
    andn rax, rdx, rax
.scan:
    test r10d, r10d
    jnz .continue
.find:
    test rax, rax
    jz .next
    tzcnt rcx, rax
    lea r10d, [rbx + rcx]
    mov [T + TC.save + 152], r11d
    mov rdx, -1
    bzhi rdx, rdx, rcx
    or rax, rdx
.continue:
    not rax
    test rax, rax
    jz .next
    tzcnt rcx, rax
    lea edx, [rbx + rcx]
    not rax
    mov rsi, -1
    shl rsi, cl
    and rax, rsi
    push rax
    push r8
    push r9
    push r11
    call .line
    pop r11
    pop r9
    pop r8
    pop rax
    xor r10d, r10d
    jmp .find
.next:
    add ebx, 64
    add r9, 8
    cmp r9, r8
    jb .word
    add r12, r13
    mov rax, [T + TC.map]
    add rax, r13
    mov [T + TC.map], rax
    inc ebp
    cmp ebp, [T + TC.rows]
    jb .row
.done:
    ret
.line:
    sub edx, r10d
    cmp edx, 2
    jb .done
    cmp dword [T + TC.layer], 0
    je .emit
    cmp dword [T + TC.turned], 0
    jne .across
    mov rdi, [T + TC.map]
    push rdx
    push r10
    call touches_model
    pop r10
    pop rdx
    test eax, eax
    jz .emit
    mov dword [T + TC.save + 152], ROLE_FOOT
.emit:
    add r10d, [raster_x]
    add edx, r10d
    dec edx
    imul r10d, r10d, 20000
    imul edx, edx, 20000
    mov ecx, [raster_y]
    add ecx, ebp
    imul ecx, ecx, 20000
    mov eax, [bed_limit]
    sub eax, [support_margin]
    cmp edx, eax
    cmovg edx, eax
    mov eax, [support_margin]
    cmp r10d, eax
    cmovl r10d, eax
    cmp edx, r10d
    jle .done
    cmp ecx, eax
    jl .done
    mov eax, [bed_limit + 4]
    sub eax, [support_margin]
    cmp ecx, eax
    jg .done
    mov esi, [T + TC.npoint]
    mov [T + PV_X + rsi * 4], r10d
    mov [T + PV_X + rsi * 4 + 4], edx
    mov [T + PV_Y + rsi * 4], ecx
    mov [T + PV_Y + rsi * 4 + 4], ecx
    jmp .path
.across:
    add r10d, [raster_y]
    add edx, r10d
    dec edx
    imul r10d, r10d, 20000
    imul edx, edx, 20000
    mov ecx, [raster_x]
    add ecx, ebp
    imul ecx, ecx, 20000
    mov eax, [bed_limit + 4]
    sub eax, [support_margin]
    cmp edx, eax
    cmovg edx, eax
    mov eax, [support_margin]
    cmp r10d, eax
    cmovl r10d, eax
    cmp edx, r10d
    jle .done
    cmp ecx, eax
    jl .done
    mov eax, [bed_limit]
    sub eax, [support_margin]
    cmp ecx, eax
    jg .done
    mov esi, [T + TC.npoint]
    mov [T + PV_Y + rsi * 4], r10d
    mov [T + PV_Y + rsi * 4 + 4], edx
    mov [T + PV_X + rsi * 4], ecx
    mov [T + PV_X + rsi * 4 + 4], ecx
.path:
    mov edx, 2
    mov ecx, [T + TC.save + 152]
    vcvtsd2ss xmm0, xmm0, [width_inner]
    jmp add_path

touches_model:
    lea esi, [r10 - 2]
    add edx, r10d
    inc edx
    mov ecx, esi
    shr esi, 6
    lea rdi, [rdi + rsi * 8]
    mov rax, -1
    shl rax, cl
    mov ecx, edx
    shr edx, 6
    sub edx, esi
    not ecx
    mov rsi, -1
    shr rsi, cl
.check:
    test edx, edx
    jnz .word
    and rax, rsi
.word:
    mov rcx, rdi
    sub rcx, r13
    mov r8, [rdi]
    or r8, [rcx]
    or r8, [rdi + r13]
    sub rcx, r13
    or r8, [rcx]
    or r8, [rdi + r13 * 2]
    test r8, rax
    jnz .yes
    add rdi, 8
    mov rax, -1
    dec edx
    jns .check
    xor eax, eax
    ret
.yes:
    mov eax, 1
    ret

cross_support:
    mov rsi, r12
    sub rsi, r14
    xor ecx, ecx
%ifdef AVX2
%include "src-avx2/cross-support.inc"
%else
    vpxord zmm3, zmm3, zmm3
.check:
    vmovdqu64 zmm0, [r12 + rcx]
    vmovdqu64 zmm1, [rsi + rcx]
    lea rax, [r12 + rcx]
    vpandq zmm1, zmm1, [rax + r14]
    vpandq zmm1, zmm1, [rax + r14 * 2]
    vpandnq zmm1, zmm1, zmm0
    vptestmq k1, zmm1, zmm1
    kortestb k1, k1
    jnz .done
    vpshldq zmm5, zmm0, [rax - 8], 1
    vpshrdq zmm6, zmm0, [rax + 8], 1
    vporq zmm5, zmm5, zmm6
    vpandnq zmm5, zmm5, zmm0
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jnz .done
    vmovdqu64 zmm2, [rax + r13]
    sub rax, r13
    vporq zmm2, zmm2, [rax]
    vpandnq zmm2, zmm2, zmm0
    vptestmq k1, zmm2, zmm2
    kortestb k1, k1
    jnz .done
    vporq zmm3, zmm3, zmm0
    add rcx, 64
    cmp rcx, r14
    jb .check
    vptestmq k1, zmm3, zmm3
    kortestb k1, k1
    jz .done
%endif
    mov dword [T + TC.turned], 1
    lea eax, [r13 * 8]
    mov [T + TC.rows], eax
    mov r11d, [raster_rows]
    add r11d, 63
    shr r11d, 6
    shl r11d, 3
    imul eax, r11d
    mov r14d, eax
    lea rdi, [T + RAW_X]
    lea ecx, [rax + 4096]
    shr ecx, 3
    xor eax, eax
    rep stosq
    lea rdi, [T + RAW_X + 2048]
    xor ebp, ebp
.row:
    xor ebx, ebx
.word:
    mov rax, [r12 + rbx]
    test rax, rax
    jz .next
.bits:
    tzcnt rcx, rax
    blsr rax, rax
    lea rcx, [rcx + rbx * 8]
    imul rcx, r11
    bts [rdi + rcx], ebp
    test rax, rax
    jnz .bits
.next:
    add ebx, 8
    cmp ebx, r13d
    jb .word
    add r12, r13
    inc ebp
    cmp ebp, [raster_rows]
    jb .row
    mov r12, rdi
    mov r13d, r11d
.done:
    ret
