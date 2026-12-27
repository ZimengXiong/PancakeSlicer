plan_raster:
    mov eax, [height_um]
    shr eax, 1
    add eax, 200
    xor edx, edx
    div dword [height_um]
    mov [gap_steps], eax
    cmp dword [supports], 0
    je .size
    imul eax, [height_um]
    imul eax, eax, 100
    mov edx, eax
    shr edx, 1
    cmp eax, 26700
    cmovae eax, edx
    mov [cell_step], eax
    vcvtsi2sd xmm0, xmm0, eax
    vmovsd [cell_units], xmm0
    vmovsd xmm1, [one]
    vdivsd xmm1, xmm1, xmm0
    vmovsd [cell_inv], xmm1
    shr eax, 1
    mov [cell_half], eax
    vmovsd xmm1, [width_inner]
    vmulsd xmm1, xmm1, [units]
    vdivsd xmm1, xmm1, xmm0
    vcvtsd2si eax, xmm1
    mov [rib_clearance], eax
.size:
    vmovupd xmm0, [model_size]
    vmovupd xmm1, [bed_x]
    vsubpd xmm1, xmm1, xmm0
    vmulpd xmm1, xmm1, [half]
    vmovsd xmm2, [units]
    vdivsd xmm2, xmm2, [cell_units]
    vmovddup xmm2, xmm2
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
    lea rdx, [free_rasters]
.free:
    dec ecx
    bts [rdx], ecx
    test ecx, ecx
    jnz .free
    mov ecx, [nlayers]
    mov edx, MAX_THREADS
    cmp ecx, edx
    cmovb ecx, edx
    add ecx, 16
    imul rcx, rax
    lea rsi, [rcx * 2]
    cmp dword [supports], 0
    je .alloc
    imul rdx, rax, MAX_THREADS * 2 + 8
    add rsi, rdx
    add rsi, rax
    add rsi, 8192
.alloc:
    mov rbx, rcx
    call map_small
    mov rdx, [raster_size]
    lea rax, [rax + rdx * 8]
    mov [model_grid], rax
    add rax, rbx
    mov [need_grid], rax
    imul rcx, rdx, MAX_THREADS * 2 + 8
    add rax, rcx
    mov [support_grid], rax
    lea rax, [rax + rbx + 4096]
    mov rcx, [raster_size]
    shl rcx, 3
    sub rax, rcx
    mov [low_grid], rax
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
    call hatch_cells
.grid:
    call take_raster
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
    vmovq xmm0, [r12 + r8 * 4]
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
    mov r10d, 1
    mov r13d, [raster_rows]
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
    test ecx, ecx
    jz .single
    cmp ecx, 1
    je .double
    inc ecx
    vcvtsi2sd xmm3, xmm3, ecx
    vmovddup xmm3, xmm3
    vdivpd xmm2, xmm2, xmm3
    inc ecx
    jmp .point
.double:
    vmulpd xmm2, xmm2, [half]
.single:
    add ecx, 2
.point:
    vcvtpd2dq xmm3, xmm0
    vpsubd xmm3, xmm3, xmm7
    vaddpd xmm0, xmm0, xmm2
    vmovq rdx, xmm3
    mov eax, edx
    shr rdx, 32
    cmp eax, r12d
    jae .skip
    cmp edx, r13d
    jae .skip
    imul edx, r14d
    shlx r11, r10, rax
    shr eax, 6
    add rdx, rdi
    or [rdx + rax * 8], r11
.skip:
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
    vmovdqu64 zmm4, [r11 + rbx]
    vptestmq k1, zmm4, zmm4
    kortestb k1, k1
    jz .fine_skip
    BOX rdx, 1
    vporq zmm20, zmm20, [rsi]
    vpandnq zmm3, zmm20, zmm4
    vptestmq k1, zmm3, zmm3
    kortestb k1, k1
    jz .fine_skip
    vmovdqu64 [rdi + rbx], zmm3
    mov [T + NEED_LIST + r10 * 4], ebx
    inc r10d
.fine_skip:
    add rdx, 64
    add rsi, 64
    add rbx, 64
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
    vmovdqu64 zmm4, [r11 + rbx]
    vptestmq k1, zmm4, zmm4
    kortestb k1, k1
    jz .std_skip
    BOX rsi, 1
    vpandnq zmm3, zmm20, zmm4
    vptestmq k1, zmm3, zmm3
    kortestb k1, k1
    jz .std_skip
    vmovdqu64 [rdi + rbx], zmm3
    mov [T + NEED_LIST + r10 * 4], ebx
    inc r10d
.std_skip:
    add rsi, 64
    add rbx, 64
    cmp rbx, r13
    jb .standard
    jmp .layer_done
.thick:
    vmovdqu64 zmm4, [r11 + rbx]
    vptestmq k1, zmm4, zmm4
    kortestb k1, k1
    jz .thick_skip
    BOX rsi, 2
    vpandnq zmm3, zmm20, zmm4
    vptestmq k1, zmm3, zmm3
    kortestb k1, k1
    jz .thick_skip
    vmovdqu64 [rdi + rbx], zmm3
    mov [T + NEED_LIST + r10 * 4], ebx
    inc r10d
.thick_skip:
    add rsi, 64
    add rbx, 64
    cmp rbx, r13
    jb .thick
.layer_done:
    mov [T + TC.needs], r10d
    jmp record_bridge_need

phase_columns:
    mov r14d, [raster_stride]
    mov r13, [raster_size]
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
    mov rdx, [support_grid]
    add rdx, rax
    vpxorq zmm5, zmm5, zmm5
.down:
    sub rsi, r13
    sub rdx, r13
    vmovdqu64 zmm6, [rdx]
    vporq zmm5, zmm5, zmm6
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jz .next
    call exclude_model
    vpandnq zmm5, zmm20, zmm5
    mov r8, rsi
    mov r9, rsi
    mov r10d, [gap_steps]
.gap:
    add r8, r13
    sub r9, r13
    mov r11, r8
    call box_2
    vpandnq zmm5, zmm20, zmm5
    cmp dword [gap_steps], 1
    jne .fullgap
    mov r11, r9
    call box_2
    vpandnq zmm20, zmm6, zmm20
    vpandnq zmm5, zmm20, zmm5
    jmp .tight
.fullgap:
    mov r11, r9
    call box_2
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
    mov r11, rdi
    call box_2
    vmovdqa64 zmm4, zmm20
    call exclude_model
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
    mov r11, rsi
    call box_1
    vmovdqa64 zmm6, zmm20
    mov r11, rdi
    call box_1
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

seed_columns:
    mov r13, [raster_size]
    mov ebp, [T + TC.needs]
    test ebp, ebp
    jz .done
    mov eax, [T + TC.layer]
    dec eax
    jz .done
    sub eax, [gap_steps]
    js .clean
    imul rax, [raster_size]
    add rax, [support_grid]
    mov rdi, rax
    mov rsi, [T + TC.map]
    imul eax, [T + TC.layer], LAYER_BYTES
    add rax, [layers]
    mov ecx, [rax + LAYER.nc]
    cmp ecx, [rax + LAYER.nc - LAYER_BYTES]
    jae .open
    mov rdx, [rax + LAYER.raster]
    mov r10, [rax + LAYER.raster - LAYER_BYTES]
    xor ebx, ebx
.border:
    lea r11, [rsi + rbx]
    call box_1
%ifdef AVX2
    vmovdqu ymm5, [rdx + rbx]
    vpandn ymm5, ymm5, ymm10
    vptest ymm5, ymm5
    jz .next_border
    lea r11, [r10 + rbx]
    call box_3
    vpandn ymm5, ymm10, ymm5
    vptest ymm5, ymm5
%else
    vmovdqu64 zmm5, [rdx + rbx]
    vpandnq zmm5, zmm5, zmm20
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jz .next_border
    lea r11, [r10 + rbx]
    call box_3
    vpandnq zmm5, zmm20, zmm5
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
%endif
    jnz .open
.next_border:
    add ebx, NEED_BLOCK
    cmp ebx, r13d
    jb .border
    jmp .expand
.open:
    xor edx, edx
.expand:
    lea r12d, [r14 + r14 * 4 + 8 + NEED_BLOCK - 1]
    and r12d, -NEED_BLOCK
    xor ebx, ebx
    xor r8d, r8d
.interval:
    mov r9d, [T + NEED_LIST + r8 * 4]
    mov eax, r9d
    sub eax, r12d
    cmp eax, ebx
    cmovg ebx, eax
    add r9d, r12d
    add r9d, NEED_BLOCK
    cmp r9d, r13d
    cmova r9d, r13d
    cmp ebx, r9d
    jae .next
.block:
    lea r11, [rsi + rbx]
    call box_5
%ifdef AVX2
    vptest ymm10, ymm10
    jz .empty
    test rdx, rdx
    jz .store
    vmovdqa ymm5, ymm10
    lea r11, [rdx + rbx]
    call box_2
    vpand ymm10, ymm10, ymm5
.store:
    vmovdqu [rdi + rbx], ymm10
%else
    vptestmq k1, zmm20, zmm20
    kortestb k1, k1
    jz .empty
    test rdx, rdx
    jz .store
    vmovdqa64 zmm5, zmm20
    lea r11, [rdx + rbx]
    call box_2
    vpandq zmm20, zmm20, zmm5
.store:
    vmovdqu64 [rdi + rbx], zmm20
%endif
.empty:
    add ebx, NEED_BLOCK
    cmp ebx, r9d
    jb .block
.next:
    inc r8d
    cmp r8d, ebp
    jb .interval
.clean:
    mov ecx, ebp
    jmp clear_needs
.done:
    ret

box_1:
    BOX r11, 1
    ret

box_2:
    BOX r11, 2
    ret

exclude_model:
    mov r11, rsi
    cmp dword [rib_clearance], 3
    jb box_2
    ja box_5
    cmp dword [cell_step], 18000
    jae box_5
box_3:
    BOX r11, 3
    ret

box_5:
    BOX r11, 5
    ret

phase_ribs:
    mov eax, 1
    lock xadd [next_rib], eax
    cmp eax, [nlayers]
    jae .done
    mov [T + TC.layer], eax
    imul ebx, eax, LAYER_BYTES
    add rbx, [layers]
    mov rdx, [T + TC.overflow]
    mov [rbx + LAYER.ribs], rdx
    push rbx
    mov r14, [raster_size]
    imul rax, r14
    add rax, [support_grid]
    mov r12, rax
    mov r13d, [raster_stride]
    mov eax, [raster_rows]
    mov [T + TC.rows], eax
    mov dword [T + TC.turned], 0
    mov eax, [rib_pitch]
    mov [T + TC.rib_pitch], eax
    cmp dword [T + TC.layer], 0
    jne .normal
    vmovsd xmm0, [width_inner]
    vsubsd xmm0, xmm0, [first_loss]
    vmulsd xmm0, xmm0, [units]
    vcvtsd2si eax, xmm0
    mov [T + TC.rib_pitch], eax
    push r12
    mov r12, [low_grid]
    mov dword [T + TC.rib_kind], ROLE_LOW
    call .rows
    pop r12
.normal:
    test dword [T + TC.layer], 1
    jz .along
    call cross_support
.along:
    mov dword [T + TC.rib_kind], ROLE_INTERFACE
    call .rows
    mov dword [T + TC.rib_kind], ROLE_SUPPORT
    cmp dword [T + TC.layer], 0
    je .base
    imul eax, [T + TC.rib_pitch], 2
    mov [T + TC.rib_pitch], eax
.base:
    call .rows
    call .recess
    pop rbx
    mov rax, [T + TC.overflow]
    mov [rbx + LAYER.limit], rax
    mov rcx, [rbx + LAYER.ribs]
    cmp rcx, rax
    je phase_ribs
    cmp dword [rcx + 12], ROLE_LOW
    jae .count_low
    cmp dword [rax - 4], ROLE_LOW
    jb .test_layer
.count_low:
    lock inc dword [low_layer]
.test_layer:
    cmp dword [gap_steps], 1
    jne phase_ribs
    mov ebp, [T + TC.layer]
    test ebp, ebp
    jz phase_ribs
    mov r12, rbx
    mov rbx, [r12 + LAYER.ribs]
    mov eax, [cell_step]
    cmp eax, [support_margin]
    sbb r14, r14
.test:
    cmp rbx, [r12 + LAYER.limit]
    jae phase_ribs
    cmp dword [rbx + 12], ROLE_LOW
    jae phase_ribs
    mov r10d, [rbx + 8]
    lea eax, [rbp - 1]
    call project_rib
    mov r8d, [raster_stride]
    shl r8d, 3
    vpextrd r11d, xmm1, 2
    imul r11d, [cell_step]
    cmp r10d, r11d
    sbb r11d, r11d
    and r11d, r14d
    sub eax, 1
    sub eax, r8d
    cmp esi, 1
    je .wide
    dec ecx
    add ecx, r8d
    add eax, r11d
    add ecx, r11d
    mov r11d, eax
    and r11d, 7
    mov r9d, r14d
    and r9d, 8
    or r9d, 7
.column:
    mov edx, eax
    shr edx, 3
    movzx edx, word [rdi + rdx]
    shrx edx, edx, r11d
    test edx, r9d
    jnz .foot
    add eax, r8d
    cmp eax, ecx
    jle .column
    jmp .advance
.wide:
    and r11d, r8d
    sub eax, r11d
    sub ecx, r8d
    sub ecx, r11d
    inc ecx
    mov r11, -1
    shlx r11, r11, rax
    and eax, -64
    mov esi, [raster_stride]
    mov r9d, eax
    shr r9d, 3
    add rdi, r9
    sub ecx, eax
    lea r8, [rdi + rsi * 2]
.chunk:
    mov rax, [rdi]
    or rax, [rdi + rsi]
    or rax, [r8]
    mov r9, [r8 + rsi]
    and r9, r14
    or rax, r9
    and rax, r11
    cmp ecx, 64
    jb .tail
    test rax, rax
    jnz .foot
    add rdi, 8
    add r8, 8
    sub ecx, 64
    mov r11, -1
    jmp .chunk
.tail:
    inc ecx
    bzhi rax, rax, rcx
    test rax, rax
    jz .advance
.foot:
    mov dword [rbx + 12], ROLE_FOOT
.advance:
    add rbx, 16
    jmp .test
.recess:
    mov eax, [T + TC.layer]
    test eax, eax
    jz .done
    lea ecx, [rax + 1]
    cmp ecx, [nlayers]
    jae .done
    imul ecx, ecx, LAYER_BYTES
    add rcx, [layers]
    cmp dword [rcx + LAYER.grounded], 0
    jne .done
    cmp dword [height_um], 160
    jb .done
    cmp dword [rib_clearance], 2
    ja .done
    mov r14d, [raster_stride]
    mov r13, [raster_size]
    imul rax, r13
    mov rsi, [model_grid]
    add rsi, rax
    mov r10, [support_grid]
    add r10, rax
    lea r8, [rsi + r13]
    mov r9, rsi
    sub r9, r13
    lea r12, [T + UX + 4096]
    xor ebx, ebx
    xor ebp, ebp
.recess_block:
%ifdef AVX2
    vmovdqu ymm5, [rsi + rbx]
    vpandn ymm5, ymm5, [r8 + rbx]
    vptest ymm5, ymm5
    jz .recess_empty
    lea r11, [rsi + rbx]
    call box_2
    vpandn ymm5, ymm10, ymm5
    vptest ymm5, ymm5
    jz .recess_empty
    lea r11, [r9 + rbx]
    call box_1
    vpand ymm5, ymm10, ymm5
    lea r11, [r10 + rbx]
    call box_2
    vpandn ymm5, ymm10, ymm5
    vptest ymm5, ymm5
    jz .recess_empty
    inc ebp
.recess_empty:
    vmovdqu [r12 + rbx], ymm5
%else
    vmovdqu64 zmm5, [rsi + rbx]
    vpandnq zmm5, zmm5, [r8 + rbx]
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jz .recess_empty
    lea r11, [rsi + rbx]
    call box_2
    vpandnq zmm5, zmm20, zmm5
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jz .recess_empty
    lea r11, [r9 + rbx]
    call box_1
    vpandq zmm5, zmm20, zmm5
    lea r11, [r10 + rbx]
    call box_2
    vpandnq zmm5, zmm20, zmm5
    vptestmq k1, zmm5, zmm5
    kortestb k1, k1
    jz .recess_empty
    inc ebp
.recess_empty:
    vmovdqu64 [r12 + rbx], zmm5
%endif
    add ebx, NEED_BLOCK
    cmp ebx, r13d
    jb .recess_block
    test ebp, ebp
    jz .done
    lea rdi, [r12 + r13]
    mov ecx, r14d
    xor eax, eax
    rep stosq
    mov eax, [cell_step]
    mov [T + TC.rib_pitch], eax
    mov eax, [raster_rows]
    mov [T + TC.rows], eax
    mov dword [T + TC.turned], 0
    mov dword [T + TC.rib_kind], ROLE_LOW
    mov r13, r14
    call .rows
    call cross_support
    jmp .rows
.rows:
    mov dword [T + TC.rib_row], 0
    mov dword [T + TC.light], 0
.row:
    mov eax, [T + TC.rib_row]
    add eax, [cell_half]
    xor edx, edx
    mov ecx, [cell_step]
    div ecx
    mov ebp, eax
    cmp ebp, [T + TC.rows]
    jae .done
    imul rax, r13
    lea r9, [r12 + rax]
    lea r8, [r9 + r13]
    xor ebx, ebx
    xor r10d, r10d
.word:
    mov rax, [r9]
    mov r11d, [T + TC.rib_kind]
    test rax, rax
    jz .scan
    cmp r11d, ROLE_LOW
    jne .ordinary
    cmp dword [T + TC.layer], 0
    je .scan
    mov rsi, r9
    sub rsi, r13
    mov rcx, [rsi]
    sub rsi, r13
    or rcx, [rsi]
    or rcx, [r9 + r13]
    or rcx, [r9 + r13 * 2]
    andn rax, rcx, rax
    jmp .scan
.ordinary:
    mov rcx, [r9 + r14]
    cmp dword [T + TC.turned], 0
    jne .mask
    and rcx, [r9 + r14 * 2]
.mask:
    cmp r11d, ROLE_SUPPORT
    je .body
    andn rax, rcx, rax
    jmp .scan
.body:
    and rax, rcx
.scan:
    test r10d, r10d
    jnz .continue
.find:
    test rax, rax
    jz .next
    tzcnt rcx, rax
    lea r10d, [rbx + rcx]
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
    mov eax, [T + TC.rib_pitch]
    add [T + TC.rib_row], eax
    xor dword [T + TC.light], 1
    jmp .row
.done:
    ret
.line:
    sub edx, r10d
    lea eax, [rdx - 1]
    imul eax, [cell_step]
    cmp eax, 30000
    jb .done
    cmp r11d, ROLE_LOW
    jne .classify
    cmp dword [T + TC.layer], 0
    je .valid
    cmp eax, 200000
    jb .done
    mov ecx, [T + TC.layer]
    xor ecx, [T + TC.turned]
    and ecx, 1
    shl ecx, 4
    or r11d, ecx
    jmp .valid
.classify:
    cmp dword [T + TC.rib_kind], ROLE_SUPPORT
    jne .valid
    cmp eax, 100000
    jb .done
    cmp dword [T + TC.layer], 0
    je .valid
    cmp dword [T + TC.light], 0
    je .valid
    mov eax, edx
    shr eax, 1
    add eax, r10d
    push rdx
    push rax
    mov eax, [T + TC.rib_pitch]
    add eax, [cell_half]
    xor edx, edx
    mov ecx, [cell_step]
    div ecx
    mov ecx, ebp
    sub ecx, eax
    imul ecx, r13d
    mov esi, ebp
    add esi, eax
    imul esi, r13d
    pop rax
    pop rdx
    bt [r12 + rcx], eax
    jnc .valid
    bt [r12 + rsi], eax
    jc .done
.valid:
    cmp dword [T + TC.turned], 0
    jne .across
.emit:
    add r10d, [raster_x]
    add edx, r10d
    dec edx
    mov ecx, [cell_step]
    imul r10d, ecx
    imul edx, ecx
    imul ecx, [raster_y]
    add ecx, [T + TC.rib_row]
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
    jmp .path
.across:
    add r10d, [raster_y]
    add edx, r10d
    dec edx
    mov ecx, [cell_step]
    imul r10d, ecx
    imul edx, ecx
    imul ecx, [raster_x]
    add ecx, [T + TC.rib_row]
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
.path:
    mov rsi, [T + TC.overflow]
    mov rax, rsi
    sub rax, T
    mov rdi, THREAD_BYTES - 16
    cmp rax, rdi
    ja too_complex
    mov [rsi], r10d
    mov [rsi + 4], edx
    mov [rsi + 8], ecx
    mov [rsi + 12], r11d
    add qword [T + TC.overflow], 16
    ret

cross_support:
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
    lea ecx, [rax * 2 + 4096]
    shr ecx, 3
    xor eax, eax
    rep stosq
    lea rdi, [T + RAW_X + 2048]
    mov r10, [raster_size]
    mov rcx, r11
    mov ebp, [raster_rows]
    mov r8, rdi
.row:
    mov r9, r12
    lea rbx, [r12 + r13]
    mov rdi, r8
.word:
    mov rax, r9
%assign k 0
%rep 8
    vmovq xmm%+k, [rax]
%if k == 0
    vmovdqa xmm8, xmm0
%else
    vpor xmm8, xmm8, xmm%+k
%endif
    add rax, r13
%assign k k+1
%endrep
    vptest xmm8, xmm8
    jz .empty
    mov rax, r9
%assign k 0
%rep 8
    vmovq xmm8, [rax + r10]
    vpand xmm8, xmm8, [rax + r10 * 2]
    vpand xmm8, xmm8, xmm%+k
    vinserti128 ymm%+k, ymm%+k, xmm8, 1
    add rax, r13
%assign k k+1
%endrep
    vpunpcklbw ymm0, ymm0, ymm1
    vpunpcklbw ymm2, ymm2, ymm3
    vpunpcklbw ymm4, ymm4, ymm5
    vpunpcklbw ymm6, ymm6, ymm7
    vpunpcklwd ymm1, ymm0, ymm2
    vpunpckhwd ymm3, ymm0, ymm2
    vpunpcklwd ymm5, ymm4, ymm6
    vpunpckhwd ymm7, ymm4, ymm6
    vpunpckldq ymm0, ymm1, ymm5
    vpunpckhdq ymm2, ymm1, ymm5
    vpunpckldq ymm4, ymm3, ymm7
    vpunpckhdq ymm6, ymm3, ymm7
%macro RIB_BYTES 1
    vpermq ymm8, %1, 0xd8
    vptest xmm8, xmm8
    jz %%next
    call .tile
%%next:
    lea rdi, [rdi + rcx * 8]
    vextracti128 xmm8, ymm8, 1
    vptest xmm8, xmm8
    jz %%skip
    call .tile
%%skip:
    lea rdi, [rdi + rcx * 8]
%endmacro
    RIB_BYTES ymm0
    RIB_BYTES ymm2
    RIB_BYTES ymm4
    RIB_BYTES ymm6
    jmp .next
.empty:
    mov rdx, rcx
    shl rdx, 6
    add rdi, rdx
.next:
    add r9, 8
    cmp r9, rbx
    jb .word
    lea r12, [r12 + r13 * 8]
    inc r8
    sub ebp, 8
    jg .row
    lea r12, [T + RAW_X + 2048]
    mov r13d, r11d
    ret
.tile:
    lea rdx, [rdi + rcx * 8]
    lea rsi, [rdx + r14]
    vmovdqa xmm9, xmm8
%rep 8
    sub rdx, rcx
    sub rsi, rcx
    vpmovmskb eax, xmm9
    vpaddb xmm9, xmm9, xmm9
    mov [rdx], al
    mov [rsi], ah
%endrep
    ret

project_rib:
    imul rax, [raster_size]
    add rax, [model_grid]
    mov rdi, rax
    vmovddup xmm0, [cell_inv]
    vmovq xmm1, [rbx]
    vpinsrd xmm1, xmm1, r10d, 2
    vcvtdq2pd ymm1, xmm1
    vinsertf128 ymm0, ymm0, xmm0, 1
    vmulpd ymm1, ymm1, ymm0
    vcvtpd2dq xmm1, ymm1
    vmovd eax, xmm1
    vpextrd ecx, xmm1, 1
    vpextrd edx, xmm1, 2
    mov esi, [raster_stride]
    shl esi, 3
    test ebp, 1
    jnz .across
    sub edx, [raster_y]
    imul edx, esi
    sub edx, [raster_x]
    add eax, edx
    add ecx, edx
    mov esi, 1
    ret
.across:
    sub edx, [raster_x]
    sub eax, [raster_y]
    sub ecx, [raster_y]
    imul eax, esi
    imul ecx, esi
    add eax, edx
    add ecx, edx
    ret

ground_ribs:
    mov r12, [layers]
    mov ebp, 1
    mov r13d, [rib_reach]
    mov eax, [cell_step]
    cmp eax, [support_margin]
    jb .layer
    imul eax, r13d, 6
    xor edx, edx
    mov ecx, 5
    div ecx
    mov r13d, eax
.layer:
    cmp ebp, [nlayers]
    jae .done
    add r12, LAYER_BYTES
    mov r14, [r12 + LAYER.ribs]
    mov rbx, r14
    cmp rbx, [r12 + LAYER.limit]
    jae .next
    lea rdi, [T + LINE_FIRST]
    mov ecx, 512
    xor eax, eax
    rep stosq
    mov rsi, [r12 + LAYER.ribs - LAYER_BYTES]
    mov edx, 1
.index:
    cmp rsi, [r12 + LAYER.limit - LAYER_BYTES]
    jae .rib
    cmp dword [rsi + 12], ROLE_LOW
    jae .skip
    mov eax, [rsi + 8]
    shr eax, 16
    mov ecx, [T + LINE_FIRST + rax * 4]
    mov [T + LINE_FIRST + rax * 4], edx
    mov [T + RAW_X + rdx * 4], ecx
.skip:
    add rsi, 16
    inc edx
    jmp .index
.rib:
    cmp rbx, [r12 + LAYER.limit]
    jae .next
    cmp dword [rbx + 12], ROLE_FOOT
    jae .keep
    mov r8d, [rbx]
    mov r9d, [rbx + 4]
    mov r10d, [rbx + 8]
    sub r8d, r13d
    add r9d, r13d
    mov r11d, r8d
    xor eax, eax
    sar r11d, 16
    cmovs r11d, eax
    mov edi, r9d
    shr edi, 16
    mov rsi, [r12 + LAYER.ribs - LAYER_BYTES]
    sub rsi, 16
.bucket:
    mov edx, [T + LINE_FIRST + r11 * 4]
    test edx, edx
    jz .more
.scan:
    mov eax, edx
    shl rax, 4
    add rax, rsi
    mov ecx, [rax + 8]
    cmp ecx, r8d
    jl .miss
    cmp ecx, r9d
    jg .miss
    mov ecx, [rax]
    sub ecx, r13d
    cmp r10d, ecx
    jl .miss
    mov ecx, [rax + 4]
    add ecx, r13d
    cmp r10d, ecx
    jg .miss
    cmp r13d, [rib_reach]
    je .keep
    mov ecx, [rax]
    sub ecx, r10d
    jg .corner
    mov ecx, r10d
    sub ecx, [rax + 4]
    jle .keep
.corner:
    mov eax, [rax + 8]
    sub eax, [rbx]
    jl .distance
    add eax, [rbx]
    sub eax, [rbx + 4]
    jle .keep
.distance:
    cdqe
    imul rax, rax
    imul rcx, rcx
    add rax, rcx
    mov ecx, r13d
    imul rcx, rcx
    cmp rax, rcx
    jbe .keep
.miss:
    mov edx, [T + RAW_X + rdx * 4]
    test edx, edx
    jnz .scan
.more:
    inc r11d
    cmp r11d, edi
    jbe .bucket
.model:
    mov eax, ebp
    sub eax, [gap_steps]
    dec eax
    js .drop
    call project_rib
    mov r8d, [raster_stride]
    dec eax
    dec ecx
.point:
    mov edx, eax
    shr edx, 3
    add rdx, rdi
    movzx r9d, word [rdx]
    movzx r10d, word [rdx + r8]
    sub rdx, r8
    or r9d, r10d
    or r9w, [rdx]
    mov edx, eax
    and edx, 7
    shrx r9d, r9d, edx
    test r9d, 7
    jnz .keep
    add eax, esi
    cmp eax, ecx
    jle .point
    jmp .drop
.drop:
    add rbx, 16
    jmp .rib
.keep:
    vmovdqu xmm0, [rbx]
    vmovdqu [r14], xmm0
    add r14, 16
    jmp .drop
.next:
    mov [r12 + LAYER.limit], r14
    inc ebp
    jmp .layer
.done:
    ret

support_paths:
    cmp dword [supports], 0
    je .done
    mov eax, [T + TC.layer]
    imul eax, eax, LAYER_BYTES
    add rax, [layers]
    mov rbx, [rax + LAYER.ribs]
    mov rbp, [rax + LAYER.limit]
    lea r12, [T + PV_X]
    lea r13, [T + PV_Y]
    test dword [T + TC.layer], 1
    jz .rib
    xchg r12, r13
.rib:
    cmp rbx, rbp
    jae .done
    mov esi, [T + TC.npoint]
    mov ecx, [rbx + 12]
    mov edx, esi
    xor r14d, r14d
    cmp ecx, ROLES
    jb .append
    xchg r12, r13
.append:
    cmp edx, POINTS - PATHS
    jae too_complex
    mov eax, [rbx + r14 * 4]
    mov [r12 + rdx * 4], eax
    xor r14d, 1
    mov eax, [rbx + r14 * 4]
    mov [r12 + rdx * 4 + 4], eax
    mov r8d, [rbx + 8]
    mov [r13 + rdx * 4], r8d
    mov [r13 + rdx * 4 + 4], r8d
    add edx, 2
    add rbx, 16
    cmp rbx, rbp
    jae .flush
    cmp ecx, ROLE_LOW
    jb .link
    cmp dword [T + TC.layer], 0
    jne .flush
.link:
    cmp ecx, [rbx + 12]
    jne .flush
    cmp eax, [rbx + r14 * 4]
    jne .flush
    mov eax, [rbx + 8]
    sub eax, r8d
    mov r9d, [rib_pitch]
    cmp ecx, ROLE_SUPPORT
    jne .close
    imul r9d, r9d, 4
.close:
    cmp eax, r9d
    ja .flush
    cmp eax, 60000
    jbe .append
    push rdx
    push rcx
    push rsi
    mov eax, [T + TC.layer]
    imul rax, [raster_size]
    add rax, [support_grid]
    mov rdi, rax
    mov eax, [rbx + r14 * 4]
    mov edx, [rbx + 8]
    sub edx, [cell_half]
    add r8d, [cell_half]
    vmovd xmm0, eax
    vpinsrd xmm0, xmm0, r8d, 1
    vpinsrd xmm0, xmm0, edx, 2
    vcvtdq2pd ymm0, xmm0
    vbroadcastsd ymm1, [cell_inv]
    vmulpd ymm0, ymm0, ymm1
    vcvtpd2dq xmm0, ymm0
    vmovd eax, xmm0
    vpextrd ecx, xmm0, 1
    vpextrd edx, xmm0, 2
    mov esi, [raster_stride]
    shl esi, 3
    test dword [T + TC.layer], 1
    jz .along
    sub eax, [raster_y]
    imul eax, esi
    sub eax, [raster_x]
    add ecx, eax
    add edx, eax
    mov esi, 1
    jmp .test
.along:
    sub eax, [raster_x]
    sub ecx, [raster_y]
    sub edx, [raster_y]
    imul ecx, esi
    imul edx, esi
    add ecx, eax
    add edx, eax
.test:
    bt [rdi], ecx
    jnc .blocked
    add ecx, esi
    cmp ecx, edx
    jle .test
    stc
.blocked:
    pop rsi
    pop rcx
    pop rdx
    jnc .flush
    jmp .append
.flush:
    cmp ecx, ROLES
    jb .store
    and ecx, ROLES - 1
    xchg r12, r13
.store:
    sub edx, esi
    vcvtsd2ss xmm0, xmm0, [width_inner]
    call add_path
    jmp .rib
.done:
    ret
