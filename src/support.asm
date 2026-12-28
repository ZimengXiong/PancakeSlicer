%define BAND_ROOM 768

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
    mov edi, [cell_step]
    mov ecx, [raster_x]
    add ecx, 12
    neg ecx
    imul ecx, edi
    mov [stray_x], ecx
    mov ecx, [raster_y]
    add ecx, 12
    neg ecx
    imul ecx, edi
    mov [stray_y], ecx
    mov ecx, [raster_stride]
    lea ecx, [rcx * 8 - 24]
    imul ecx, edi
    mov [stray_w], ecx
    lea ecx, [rdx - 24]
    imul ecx, edi
    mov [stray_h], ecx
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
    mov rbx, rcx
    call map_small
    mov rdx, [raster_size]
    lea rax, [rax + rdx * 8]
    mov [model_grid], rax
    add rax, rbx
    mov [need_grid], rax
    mov rbx, [raster_size]
    shr ebx, 6
    lea eax, [rbx + BAND_ROOM - 1]
    xor edx, edx
    mov ecx, BAND_ROOM
    div ecx
    mov ecx, ebx
    shr ecx, 5
    cmp ecx, [ncpus]
    cmova ecx, [ncpus]
    cmp eax, ecx
    cmovb eax, ecx
    mov ecx, 32
    cmp eax, ecx
    cmova eax, ecx
    mov ecx, eax
    lea eax, [rbx + rcx - 1]
    xor edx, edx
    div ecx
    mov [band_chunks], eax
    mov ecx, eax
    lea eax, [rbx + rcx - 1]
    xor edx, edx
    div ecx
    mov [bands], eax
    mov ecx, [raster_stride]
    lea eax, [rcx * 3 + 71]
    shr eax, 6
    mov [band_reach], eax
    lea ecx, [rcx * 2 + 135]
    shr ecx, 6
    add eax, ecx
    mov [band_halo], eax
    ret

%define TOGGLES CROSS_KEY
%define SPOTS LINE_SOLID
%ifdef AVX2
%include "src-avx2/raster.inc"
%else
%macro SPOT_CROSSINGS 0
    vpbroadcastd ymm3, eax
    vpbroadcastd ymm4, edx
    vbroadcastsd zmm5, [cell_inv]
    vpbroadcastd ymm6, ecx
    vpbroadcastd ymm7, [raster_x]
    vpxor xmm8, xmm8, xmm8
    xor ecx, ecx
%%next:
    vcvtdq2pd zmm0, [r8 + rcx * 4]
    vmulpd zmm0, zmm0, zmm5
    vcvtpd2dq ymm0, zmm0
    vpsubd ymm1, ymm0, ymm7
    vpmaxud ymm8, ymm8, ymm1
    vpmulld ymm1, ymm3, [r9 + rcx * 4]
    vpaddd ymm0, ymm0, ymm1
    vpaddd ymm0, ymm0, ymm4
    vpminud ymm0, ymm0, ymm6
    vmovdqu [r8 + rcx * 4], ymm0
    add ecx, 8
    cmp ecx, ebp
    jb %%next
%endmacro
%macro FILL_WORDS 0
    vmovdqu64 zmm1, [rsi + rax]
    vptestmq k1, zmm1, zmm1
    kortestb k1, k1
    jz .flat
%assign span 1
%rep 6
    vpsllq zmm2, zmm1, span
    vpxorq zmm1, zmm1, zmm2
%assign span span * 2
%endrep
    vpmovq2m k1, zmm1
    kmovb r8d, k1
    lea r9d, [r8 * 2]
    xor r8d, r9d
    lea r9d, [r8 * 4]
    xor r8d, r9d
    mov r9d, r8d
    shl r9d, 4
    xor r8d, r9d
    lea r9d, [r8 * 2]
    xor r9d, r10d
    kmovb k2, r9d
    shl r8d, 24
    sar r8d, 31
    xor r10d, r8d
    vpternlogq zmm1{k2}, zmm1, zmm1, 0x55
    vporq zmm1, zmm1, [rdi + rax]
    vmovdqu64 [rdi + rax], zmm1
%endmacro
%macro ALL_WORDS 0
    vpternlogd zmm1, zmm1, zmm1, 0xFF
    vmovdqu64 [rdi + rax], zmm1
%endmacro
%macro OUTLINE_CONSTANTS 0
    vbroadcastsd zmm16, [cell_inv]
    vbroadcastsd zmm17, [one]
    vbroadcastsd zmm18, [abs_mask]
    lea eax, [r14 * 8]
    vpbroadcastd ymm20, eax
    imul eax, [raster_y]
    add eax, [raster_x]
    vpbroadcastd ymm21, eax
    vpbroadcastd ymm22, [int_one]
    vpbroadcastd ymm23, [int_seven]
%endmacro
%macro SPOT 3
    vcvtpd2dq ymm%1, zmm%2
    vcvtpd2dq ymm4, zmm%3
    vpmulld ymm4, ymm4, ymm20
    vpaddd ymm%1, ymm%1, ymm4
    vpsubd ymm%1, ymm%1, ymm21
%endmacro
%macro SHORT_OUTLINE 0
    mov ecx, ebp
    sub ecx, esi
    jle .drawn
    mov eax, 8
    cmp ecx, eax
    cmova ecx, eax
    mov eax, 0xFF
    bzhi eax, eax, ecx
    kmovb k1, eax
    vcvtdq2pd zmm0, [r8 + rsi * 4]
    vcvtdq2pd zmm1, [r8 + rsi * 4 + 4]
    vcvtdq2pd zmm2, [r9 + rsi * 4]
    vcvtdq2pd zmm3, [r9 + rsi * 4 + 4]
    vmulpd zmm0, zmm0, zmm16
    vmulpd zmm1, zmm1, zmm16
    vmulpd zmm2, zmm2, zmm16
    vmulpd zmm3, zmm3, zmm16
    SPOT 8, 1, 3
    vsubpd zmm1, zmm1, zmm0
    vsubpd zmm3, zmm3, zmm2
    vpandq zmm4, zmm1, zmm18
    vpandq zmm5, zmm3, zmm18
    vmaxpd zmm4, zmm4, zmm5
    vcvttpd2dq ymm5, zmm4
    vpaddd ymm5, ymm5, ymm22
    vpcmpd k2{k1}, ymm5, ymm23, GT
    kortestb k2, k2
    jz %%all
    kmovb edx, k2
    tzcnt ecx, edx
    jz .long
    bzhi eax, eax, ecx
    kmovb k1, eax
%%all:
    vcvtdq2pd zmm6, ymm5
    vdivpd zmm1, zmm1, zmm6
    vdivpd zmm3, zmm3, zmm6
    vpxor xmm7, xmm7, xmm7
%%step:
    SPOT 9, 0, 2
    vpcompressd ymm10{k1}{z}, ymm9
    vmovdqu [T + SPOTS + r10 * 4], ymm10
    kmovb eax, k1
    popcnt eax, eax
    add r10d, eax
    vaddpd zmm0, zmm0, zmm1
    vaddpd zmm2, zmm2, zmm3
    vpaddd ymm7, ymm7, ymm22
    vpcmpd k2{k1}, ymm5, ymm7, EQ
    kortestb k2, k2
    jz %%step
    SPOT 9, 0, 2
    vpcmpd k3{k2}, ymm9, ymm8, NE
    lea eax, [rsi + rcx]
    cmp eax, ebp
    jae %%keep
    kortestb k3, k3
    jz %%dropped
%%keep:
    vpcompressd ymm10{k2}{z}, ymm9
    vmovdqu [T + SPOTS + r10 * 4], ymm10
    kmovb eax, k2
    popcnt eax, eax
    add r10d, eax
%%dropped:
    kandnb k1, k2, k1
    kortestb k1, k1
    jnz %%step
    add esi, ecx
%endmacro
%endif

fill_raster:
    mov ebp, [T + TC.ncross]
    test ebp, ebp
    jz .done
    lea r8, [T + CROSS_POS]
    lea r9, [T + CROSS_LINE]
    mov r11d, [T + TC.jbase]
    sub r11d, [raster_y]
    js .stray
    mov eax, [T + TC.nlines]
    add eax, r11d
    cmp eax, [raster_rows]
    ja .stray
    mov ecx, [raster_size]
    lea ecx, [rcx * 8 - 1]
    lea eax, [r14 * 8]
    mov edx, r11d
    imul edx, eax
    sub edx, [raster_x]
    lea r12d, [rax - 1]
    vpbroadcastd ymm0, [r8 + rbp * 4 - 4]
    vmovdqu [r8 + rbp * 4], ymm0
    SPOT_CROSSINGS
    vmovd xmm7, r12d
    vpbroadcastd ymm7, xmm7
    vpmaxud ymm8, ymm8, ymm7
    vpcmpeqd ymm8, ymm8, ymm7
    vpmovmskb eax, ymm8
    inc eax
    jnz .stray
    lea rsi, [T + TOGGLES]
    imul r11d, r14d
    mov eax, r11d
    and eax, -WIDE
    mov r11d, eax
    mov r12d, [T + TC.nlines]
    imul r12d, r14d
    lea r12d, [r12 + rax + WIDE]
    mov ecx, [raster_size]
    cmp r12d, ecx
    cmova r12d, ecx
    vpxor xmm0, xmm0, xmm0
.zero:
    WMOVU [rsi + rax], W0
    add eax, WIDE
    cmp eax, r12d
    jb .zero
    mov ebx, 1
    xor ecx, ecx
.toggle:
    mov eax, [r8 + rcx * 4]
    mov edx, eax
    shr edx, 6
    shlx r9, rbx, rax
    xor [rsi + rdx * 8], r9
    or [rdi + rdx * 8], r9
    inc ecx
    cmp ecx, ebp
    jb .toggle
    mov eax, r11d
    xor r10d, r10d
.fill:
    FILL_WORDS
.filled:
    add eax, WIDE
    cmp eax, r12d
    jb .fill
.done:
    ret
.flat:
    test r10d, r10d
    jz .filled
    ALL_WORDS
    jmp .filled
.stray:
    mov dword [T + TC.strayed], 1
    push rdi
    lea rsi, [T + TC.setN0]
    mov eax, 4
    call hatch_sorted
    pop rdi
    mov r14d, [raster_stride]
    lea r12, [T + CROSS_SORT]
    lea r13, [T + LINE_FIRST]
    xor ebx, ebx
    vmovddup xmm6, [cell_inv]
    vmovq xmm7, [raster_x]
.stray_row:
    cmp ebx, [T + TC.nlines]
    jae .done
    mov ebp, [T + TC.jbase]
    add ebp, ebx
    sub ebp, [raster_y]
    cmp ebp, [raster_rows]
    jae .stray_next
    imul ebp, r14d
    add rbp, rdi
    mov r8d, [r13 + rbx * 4]
    mov r9d, [r13 + rbx * 4 + 4]
.stray_pair:
    lea eax, [r8 + 1]
    cmp eax, r9d
    jae .stray_next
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
    jae .stray_pair
    cmp eax, edx
    ja .stray_pair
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
    je .stray_same
    or [rbp + rax * 8], r10
.stray_more:
    inc eax
    cmp eax, edx
    jae .stray_end
    mov qword [rbp + rax * 8], -1
    jmp .stray_more
.stray_same:
    and r11, r10
.stray_end:
    or [rbp + rdx * 8], r11
    jmp .stray_pair
.stray_next:
    inc ebx
    jmp .stray_row

clear_frame:
    mov r8, rdi
    mov ebx, [raster_rows]
    mov ebp, ebx
    lea ecx, [r14 + r14 * 2]
    shr ecx, 1
    xor eax, eax
    rep stosq
    lea ecx, [rbx - 12]
    imul ecx, r14d
    lea rdi, [r8 + rcx]
    lea ecx, [r14 + r14 * 2]
    shr ecx, 1
    rep stosq
    mov rdi, r8
.sides:
    and word [rdi], 0xF000
    and word [rdi + r14 - 2], 15
    add rdi, r14
    dec ebp
    jnz .sides
    ret

rasterize:
    mov dword [T + TC.strayed], 0
    cmp dword [shell_only], 0
    je .solid
    call inner_walls
    call take_raster
    mov r14d, [raster_stride]
    jmp .edges
.solid:
    lea rsi, [T + TC.setN0]
    mov eax, 4
    call hatch_cells
    call take_raster
    mov r14d, [raster_stride]
    push rdi
    call fill_raster
    pop rdi
.edges:
    lea r8, [T + PV_X]
    lea r9, [T + PV_Y]
    OUTLINE_CONSTANTS
    PAD_POINTS
    xor ebx, ebx
    xor r10d, r10d
.path:
    cmp ebx, [T + TC.npath]
    jae .paths_done
    mov esi, [T + PA_S + rbx * 4]
    mov ebp, [T + PA_C + rbx * 4]
    lea ebp, [rbp + rsi - 1]
    inc ebx
    vpbroadcastd W2, [stray_x]
    vpbroadcastd W3, [stray_y]
    vpxor xmm0, xmm0, xmm0
    vpxor xmm1, xmm1, xmm1
    mov ecx, esi
.inside:
    vpaddd W4, W2, [r8 + rcx * 4]
    vpaddd W5, W3, [r9 + rcx * 4]
    vpmaxud W0, W0, W4
    vpmaxud W1, W1, W5
    add ecx, WIDE / 4
    cmp ecx, ebp
    jbe .inside
    STRAYS 0, 1
    jnz .stray_path
.batch:
    cmp r10d, 4096
    jb .roomy
    call .stamp
.roomy:
    SHORT_OUTLINE
    jmp .batch
.drawn:
    jmp .path
.stray_path:
    mov dword [T + TC.strayed], 1
    call .stamp
    vmovddup xmm6, [cell_inv]
    vmovq xmm7, [raster_x]
    lea r12d, [r14 * 8]
    mov r13d, [raster_rows]
    mov r10d, 1
    LOADPT xmm0, r8, r9, rsi
    vmulpd xmm0, xmm0, xmm6
.stray_edge:
    inc esi
    LOADPT xmm1, r8, r9, rsi
    vmulpd xmm1, xmm1, xmm6
    vsubpd xmm2, xmm1, xmm0
    vandpd xmm3, xmm2, [abs_mask]
    vunpckhpd xmm4, xmm3, xmm3
    vmaxsd xmm3, xmm3, xmm4
    vcvttsd2si ecx, xmm3
    test ecx, ecx
    jz .stray_single
    cmp ecx, 1
    je .stray_double
    inc ecx
    vcvtsi2sd xmm3, xmm3, ecx
    vmovddup xmm3, xmm3
    vdivpd xmm2, xmm2, xmm3
    inc ecx
    jmp .stray_point
.stray_double:
    vmulpd xmm2, xmm2, [half]
.stray_single:
    add ecx, 2
.stray_point:
    vcvtpd2dq xmm3, xmm0
    vpsubd xmm3, xmm3, xmm7
    vaddpd xmm0, xmm0, xmm2
    vmovq rdx, xmm3
    mov eax, edx
    shr rdx, 32
    cmp eax, r12d
    jae .stray_skip
    cmp edx, r13d
    jae .stray_skip
    imul edx, r14d
    shlx r11, r10, rax
    shr eax, 6
    add rdx, rdi
    or [rdx + rax * 8], r11
.stray_skip:
    dec ecx
    jnz .stray_point
    vmovapd xmm0, xmm1
    cmp esi, ebp
    jb .stray_edge
    xor r10d, r10d
    jmp .path
.paths_done:
    call .stamp
    cmp dword [T + TC.strayed], 0
    je .stamped
    cmp dword [supports], 0
    je .stamped
    jmp clear_frame
.stamp:
    mov r12d, 1
    xor ecx, ecx
    test r10d, r10d
    jz .stamped
.spot:
    mov eax, [T + SPOTS + rcx * 4]
    mov edx, eax
    shr edx, 6
    shlx r11, r12, rax
    or [rdi + rdx * 8], r11
    inc ecx
    cmp ecx, r10d
    jb .spot
.stamped:
    xor r10d, r10d
    ret
.long:
    inc esi
    vmovapd xmm4, xmm0
    vmovapd xmm5, xmm2
    vaddsd xmm6, xmm0, xmm1
    vaddsd xmm7, xmm2, xmm3
    vmovsd xmm9, [edge_slack]
%macro SAME_CELL 6
    vminsd xmm%5, xmm%1, xmm%2
    vmaxsd xmm%6, xmm%1, xmm%2
    vsubsd xmm%5, xmm%5, xmm9
    vaddsd xmm%6, xmm%6, xmm9
    vcvtsd2si %3, xmm%5
    vcvtsd2si %4, xmm%6
    cmp %3, %4
%endmacro
    SAME_CELL 4, 6, eax, edx, 10, 11
    je .upright
    SAME_CELL 5, 7, eax, edx, 10, 11
    jne .slanted
    mov ecx, eax
    vsubsd xmm10, xmm6, xmm9
    vaddsd xmm11, xmm6, xmm9
    vcvtsd2si eax, xmm10
    vcvtsd2si edx, xmm11
    cmp eax, edx
    jne .slanted
    vcvtsd2si edx, xmm4
    cmp eax, edx
    jle .rightward
    xchg eax, edx
.rightward:
    sub ecx, [raster_y]
    imul ecx, r14d
    lea r11, [rdi + rcx]
    sub eax, [raster_x]
    sub edx, [raster_x]
    mov ecx, eax
    shr eax, 6
    mov r12, -1
    shlx r12, r12, rcx
    mov ecx, edx
    shr edx, 6
    not ecx
    mov r13, -1
    shrx r13, r13, rcx
    cmp eax, edx
    je .one_word
    or [r11 + rax * 8], r12
.words:
    inc eax
    cmp eax, edx
    jae .last_word
    mov qword [r11 + rax * 8], -1
    jmp .words
.one_word:
    and r13, r12
.last_word:
    or [r11 + rdx * 8], r13
    jmp .again
.upright:
    mov ecx, eax
    vsubsd xmm10, xmm7, xmm9
    vaddsd xmm11, xmm7, xmm9
    vcvtsd2si eax, xmm10
    vcvtsd2si edx, xmm11
    cmp eax, edx
    jne .slanted
    vcvtsd2si edx, xmm5
    cmp eax, edx
    jle .upward
    xchg eax, edx
.upward:
    sub edx, eax
    sub eax, [raster_y]
    imul eax, r14d
    sub ecx, [raster_x]
    mov r12d, 1
    shlx r12, r12, rcx
    shr ecx, 6
    lea r11, [rdi + rcx * 8]
    add r11, rax
.rows:
    or [r11], r12
    add r11, r14
    dec edx
    jns .rows
    jmp .again
.slanted:
    vandpd xmm10, xmm1, [abs_mask]
    vandpd xmm11, xmm3, [abs_mask]
    vmaxsd xmm10, xmm10, xmm11
    vcvttsd2si ecx, xmm10
    inc ecx
    vcvtsi2sd xmm10, xmm10, ecx
    vdivsd xmm1, xmm1, xmm10
    vdivsd xmm3, xmm3, xmm10
    mov r12d, 1
.walk:
    vcvtsd2si eax, xmm4
    vcvtsd2si edx, xmm5
    sub eax, [raster_x]
    sub edx, [raster_y]
    imul edx, r14d
    vaddsd xmm4, xmm4, xmm1
    vaddsd xmm5, xmm5, xmm3
    shlx r11, r12, rax
    shr eax, 6
    lea rdx, [rdi + rdx]
    or [rdx + rax * 8], r11
    dec ecx
    jns .walk
.again:
    jmp .batch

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

%endif

box_1:
    BOX r11, 1
    ret

box_2:
    BOX r11, 2
    ret

box_3:
    BOX r11, 3
    ret

box_5:
    BOX r11, 5
    ret

%include "columns.asm"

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
    mov rdi, [T + TC.posts]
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
