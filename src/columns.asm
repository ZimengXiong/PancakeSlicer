%define ROOM_STEP 65856
%define ROOM_ROWS (ROOM_STEP * 1)
%define ROOM_NEED (ROOM_STEP * 2)
%define ROOM_ZONE (ROOM_STEP * 3)
%define ROOM_LIVE (ROOM_STEP * 4)
%define ROOM_FAR (ROOM_STEP * 5)
%define ROOM_HUG (ROOM_STEP * 6)
%define ROOM_NEAR (ROOM_STEP * 7)
%define BAND_SPANS (SCRATCH + 1024)
%define RIB_ROOM (1 << 25)
%define NO_SPAN 0x3FFFFFFF
%define SURE 31
%define WORD_MASK ((1 << (WIDE / 8)) - 1)

%ifdef AVX2
section .rodata align=64
align 32
%assign mask 0
gather_words:
%rep 16
%assign lane 0
%assign used 0
%rep 4
%if mask & (1 << lane)
    dd lane * 2, lane * 2 + 1
%assign used used + 1
%endif
%assign lane lane + 1
%endrep
    times 8 - used * 2 dd 0
%assign mask mask + 1
%endrep
%assign mask 0
scatter_words:
%rep 16
%assign lane 0
%assign used 0
%rep 4
%if mask & (1 << lane)
    dd used * 2, used * 2 + 1
%assign used used + 1
%else
    dd 0, 0
%endif
%assign lane lane + 1
%endrep
%assign mask mask + 1
%endrep
%assign mask 0
word_lanes:
%rep 16
%assign lane 0
%rep 4
%if mask & (1 << lane)
    dq -1
%else
    dq 0
%endif
%assign lane lane + 1
%endrep
%assign mask mask + 1
%endrep
section .text
%endif

%macro PUT_CHANGE 3
%ifdef AVX2
    vpxor xmm3, xmm3, xmm3
    vpcmpeqq ymm3, ymm3, ymm%1
    vmovmskpd edx, ymm3
    xor edx, 15
%else
    kmovb edx, k2
%endif
    lea r11, [%2 * 4]
    or r11, rdx
    mov [%3], r11
%ifdef AVX2
    mov r11d, edx
    shl r11d, 5
    lea rcx, [gather_words]
    vmovdqa ymm3, [rcx + r11]
    vpermd ymm3, ymm3, ymm%1
    vmovdqu [%3 + 8], ymm3
%else
    vpcompressq zmm3{k2}{z}, zmm%1
    vmovdqu64 [%3 + 8], zmm3
%endif
    popcnt edx, edx
    lea %3, [%3 + rdx * 8 + 8]
%endmacro

%macro CHANGED 2
%ifdef AVX2
    vptest ymm%1, ymm%1
    jz %2
%else
    vptestmq k2, zmm%1, zmm%1
    kortestb k2, k2
    jz %2
%endif
%endmacro

room_left:
    mov rax, [T + TC.overflow]
    sub rax, T
    add rax, [raster_size]
    add rax, [raster_size]
    mov rcx, THREAD_BYTES - 67108864
    cmp rax, rcx
    ja too_complex
    ret

save_changes:
    call room_left
    mov r8, [T + TC.overflow]
    mov ecx, [bands]
    lea r9, [r8 + rcx * 4 + 11]
    and r9, -8
    mov dword [r8 + rcx * 4], -1
    xor r10d, r10d
    xor ebx, ebx
.band:
    mov eax, r9d
    sub eax, r8d
    mov [r8 + rbx * 4], eax
    inc ebx
    mov eax, [band_chunks]
    imul eax, ebx
    sub eax, [band_halo]
    shl eax, 6
    movsxd rdi, eax
    cmp ebx, [bands]
    cmove rdi, [raster_size]
    jmp .check
.chunk:
    WMOVU W0, [rsi + r10]
    WXOR W0, W0, [rdx + r10]
    CHANGED 0, .same
    push rdx
    PUT_CHANGE 0, r10, r9
    pop rdx
    mov ecx, [bands]
    mov [r8 + rcx * 4], r10d
.same:
    add r10, WIDE
.check:
    cmp r10, rdi
    jl .chunk
    cmp ebx, [bands]
    jb .band
    mov qword [r9], -1
    add r9, 8
    mov [T + TC.overflow], r9
    mov rax, r8
    ret

clip_need:
    mov rsi, [T + TC.map]
    cmp r12d, [gap_steps]
    jbe .open
    mov r14d, [raster_stride]
    mov r13, [raster_size]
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
    lea rdi, [T + UX + 4096]
    lea rax, [clipped_need]
    mov byte [rax + r12], 1
    xor ebx, ebx
.clip:
    lea r11, [rsi + rbx]
    call box_5
%ifdef AVX2
    vmovdqa ymm5, ymm10
    lea r11, [rdx + rbx]
    call box_2
    vpand ymm5, ymm5, ymm10
%else
    vmovdqa64 zmm5, zmm20
    lea r11, [rdx + rbx]
    call box_2
    vpandq zmm5, zmm5, zmm20
%endif
    WMOVU [rdi + rbx], W5
    add ebx, NEED_BLOCK
    cmp ebx, r13d
    jb .clip
    mov rsi, rdi
.open:
    ret

save_layer:
    push r12
    mov r12d, [T + TC.layer]
    cmp dword [T + TC.needs], 0
    je .shape
    call clip_need
    mov rdx, [model_grid]
    sub rdx, [raster_size]
    call save_changes
    lea rcx, [need_list]
    mov [rcx + r12 * 8], rax
.shape:
    imul ecx, r12d, LAYER_BYTES
    add rcx, [layers]
    mov rsi, [rcx + LAYER.raster]
    mov rdx, [rcx - LAYER_BYTES + LAYER.raster]
    call save_changes
    lea rcx, [shape_list]
    mov [rcx + r12 * 8], rax
    lea eax, [r12 + 1]
    cmp eax, [nlayers]
    jb .done
    call save_whole
.done:
    pop r12
    ret

save_first:
    push r12
    or r12d, -1
    call save_whole
    cmp dword [nlayers], 1
    jne .done
    xor r12d, r12d
    call save_whole
.done:
    pop r12
    ret

save_whole:
    mov ecx, [T + TC.layer]
    imul ecx, ecx, LAYER_BYTES
    add rcx, [layers]
    mov rsi, [rcx + LAYER.raster]
    mov rdx, [model_grid]
    sub rdx, [raster_size]
    call save_changes
    lea rcx, [shape_list + 8]
    movsxd rdx, r12d
    mov [rcx + rdx * 8], rax
    ret

toggle:
    mov rax, [rsi]
    cmp rax, rdx
    jae .done
    mov ecx, eax
    and ecx, WORD_MASK
    shr rax, 2
    and rax, -WIDE
%ifdef AVX2
    mov r8d, ecx
    shl r8d, 5
    lea r9, [scatter_words]
    vmovdqa ymm0, [r9 + r8]
    vpermd ymm0, ymm0, [rsi + 8]
    lea r9, [word_lanes]
    vpand ymm0, ymm0, [r9 + r8]
%else
    kmovb k1, ecx
    vpexpandq zmm0{k1}{z}, [rsi + 8]
%endif
    popcnt ecx, ecx
    lea rsi, [rsi + rcx * 8 + 8]
    WXOR W0, W0, [rdi + rax]
    WMOVU [rdi + rax], W0
    jmp toggle
.done:
    ret

plan_columns:
    mov eax, [nlayers]
    lea rsi, [shape_list]
    mov rsi, [rsi + rax * 8]
    mov edx, [rsi]
    add rsi, rdx
    dec eax
    imul eax, LAYER_BYTES
    add rax, [layers]
    mov rdi, [need_grid]
    mov [rax + LAYER.raster], rdi
    mov rdx, -1
    call toggle
    mov ecx, [nthreads]
    lea eax, [rcx + 4]
    xor edx, edx
    cmp ecx, 1
    cmove eax, edx
    add eax, [gap_steps]
    add eax, 3
    mov [ring_slots], eax
    lea ecx, [rax * 2 + 2]
    imul rcx, [raster_size]
    mov rbx, rcx
    mov eax, [nlayers]
    imul eax, [bands]
    lea rsi, [rcx + 12288]
    lea rax, [rax + rax * 2]
    lea rsi, [rsi + rax * 4]
    call map_small
    add rax, 4096
    mov [rings], rax
    add rax, rbx
    mov rcx, [raster_size]
    mov rdx, rax
    sub rdx, rcx
    mov [low_grid], rdx
    sub rdx, rcx
    mov [support_grid], rdx
    add rax, 4096
    mov [post_lists], rax
    mov ecx, [nlayers]
    imul ecx, [bands]
    lea rax, [rax + rcx * 8]
    mov [post_spans], rax

    lea rdi, [rib_columns]
    lea rsi, [body_columns]
    lea r8, [rib_index]
    mov r9d, [raster_stride]
    shl r9d, 3
    xor ecx, ecx
.column:
    mov eax, [rib_pitch]
    imul eax, ecx
    add eax, [cell_half]
    xor edx, edx
    mov r10d, [cell_step]
    div r10d
    cmp eax, r9d
    jae .columns_done
    bts [rdi], eax
    test ecx, 1
    jnz .odd
    bts [rsi], eax
.odd:
    mov [r8 + rax * 2], cx
    inc ecx
    jmp .column
.columns_done:
    mov [rib_lines], ecx
    lea rdi, [row_tail]
    mov eax, [raster_stride]
    dec eax
    and eax, WIDE - 1
    shr eax, 3
    inc eax
.tail:
    dec eax
    mov qword [rdi + rax * 8], -1
    jnz .tail
    ret

band_records:
    mov eax, [T + TC.band]
    mov eax, [rsi + rax * 4]
    add rsi, rax
    mov edx, [T + TC.band_to]
    add edx, [band_halo]
    shl rdx, 8
    ret

%macro WIDEN_BOX 1
widen_%1:
    mov r8, [T + TC.rooms]
    add r8, ROOM_ROWS
    movsxd rax, r10d
    movsxd rcx, r11d
    shl rax, 6
    shl rcx, 6
    push rax
    push rcx
    imul r9, r14, %1
    sub rax, r9
    and rax, -64
    add rcx, r9
.rows:
    lea rdx, [rsi + rax]
    WIDEN_BITS W5, rdx, %1
    WMOVU [r8 + rax], W5
    add rax, WIDE
    cmp rax, rcx
    jl .rows
    pop rcx
    pop rax
    sub r8, r9
.columns:
    lea rdx, [r8 + rax]
    WMOVU W5, [rdx]
%rep %1 * 2
    add rdx, r14
    WOR W5, W5, [rdx]
%endrep
    WMOVU [rdi + rax], W5
    add rax, WIDE
    cmp rax, rcx
    jl .columns
    ret
%endmacro
WIDEN_BOX 1
WIDEN_BOX 2
WIDEN_BOX 3

%macro WIDEN_LIST 1
stretch_%1:
    call band_records
    push rsi
    push rdx
    mov rdi, [T + TC.rooms]
    add rdi, ROOM_NEED
    push rdi
    call toggle
    mov r8, [rsp]
    mov rdx, [rsp + 8]
    mov rsi, [rsp + 16]
    lea r9, [r8 + ROOM_ZONE - ROOM_NEED]
    imul r10, r14, %1
    mov rax, [rsi]
    shr rax, 2
    and rax, -WIDE
    sub rax, r10
    sub rax, WIDE
    mov [T + TC.zone_low], rax
    sub r9, r10
.record:
    mov rax, [rsi]
    cmp rax, rdx
    jae .spread
    mov ecx, eax
    and ecx, WORD_MASK
    popcnt ecx, ecx
    lea rsi, [rsi + rcx * 8 + 8]
    shr rax, 2
    and rax, -WIDE
    call .chunk
    test byte [r8 + rax], (1 << %1) - 1
    jz .no_left
    sub rax, WIDE
    call .chunk
    add rax, WIDE
.no_left:
    add rax, WIDE
    test byte [r8 + rax - 1], 256 - (1 << (8 - %1))
    jz .no_right
    call .chunk
.no_right:
    mov [T + TC.zone_high], rax
    jmp .record
.spread:
    imul r10, r14, %1
    add r10, WIDE
    add [T + TC.zone_high], r10
    pop rdi
    pop rdx
    pop rsi
    jmp toggle
.chunk:
    lea r11, [r8 + rax]
    WIDEN_BITS W5, r11, %1
    lea r11, [r9 + rax]
%rep %1 * 2 + 1
    WOR W6, W5, [r11]
    WMOVU [r11], W6
    add r11, r14
%endrep
    ret
%endmacro
WIDEN_LIST 0
WIDEN_LIST 2
WIDEN_LIST 5

clear_zone:
    mov rdi, [T + TC.rooms]
    add rdi, ROOM_ZONE
    mov rax, [T + TC.zone_low]
    mov rcx, [T + TC.zone_high]
    vpxor xmm0, xmm0, xmm0
.chunk:
    WMOVU [rdi + rax], W0
    add rax, WIDE
    cmp rax, rcx
    jl .chunk
    ret

near_room:
    and eax, 15
    imul rax, rax, ROOM_STEP
    add rax, [T + TC.rooms]
    add rax, ROOM_NEAR
    ret

hug_model:
    mov eax, [T + TC.column]
    call near_room
    mov rsi, rax
    mov rdi, [T + TC.rooms]
    add rdi, ROOM_HUG
    cmp dword [rib_clearance], 3
    ja widen_3
    jb .exact
    cmp dword [cell_step], 18000
    jae widen_3
    jmp widen_1
.exact:
    sub rsi, rdi
    movsxd rax, r10d
    movsxd rcx, r11d
    shl rax, 6
    shl rcx, 6
    add rdi, rax
    sub rcx, rax
    add rsi, rdi
    shr rcx, 3
    rep movsq
    ret

phase_columns:
    mov r14d, [raster_stride]
.claim:
    mov eax, 1
    lock xadd [next_column], eax
    cmp eax, [bands]
    jae .done
    mov [T + TC.band], eax
    mov ecx, [band_chunks]
    imul eax, ecx
    add ecx, eax
    mov rdx, [raster_size]
    shr edx, 6
    cmp ecx, edx
    cmova ecx, edx
    mov [T + TC.band_from], eax
    mov [T + TC.band_to], ecx
    sub ecx, eax
    mov edx, [band_halo]
    lea ebp, [rcx + rdx * 4 + 4]
    shl ebp, 3
    lea edx, [rdx * 2 + 2]
    sub eax, edx
    movsxd rax, eax
    shl rax, 6
    lea rbx, [T + RAW_X]
    mov rdx, rbx
    sub rdx, rax
    mov [T + TC.rooms], rdx
    xor eax, eax
%assign room 0
%rep 7
    lea rdi, [rbx + room]
    mov ecx, ebp
    rep stosq
%assign room room + ROOM_STEP
%endrep
    mov r12d, [gap_steps]
.above:
    mov eax, [nlayers]
    lea eax, [rax + r12 - 1]
    and eax, 15
    imul rdi, rax, ROOM_STEP
    lea rdi, [rbx + rdi + ROOM_NEAR]
    mov ecx, ebp
    xor eax, eax
    rep stosq
    dec r12d
    jnz .above
    mov dword [T + TC.live_from], NO_SPAN
    mov dword [T + TC.live_to], -NO_SPAN
    lea rdi, [T + BAND_SPANS]
    mov ecx, 16
.no_span:
    mov dword [rdi + rcx * 8 - 8], NO_SPAN
    mov dword [rdi + rcx * 8 - 4], -NO_SPAN
    dec ecx
    jnz .no_span
    mov eax, [nlayers]
    dec eax
    mov [T + TC.lead], eax
.step:
    mov eax, [T + TC.lead]
    inc eax
    js .shaped
    lea rsi, [shape_list]
    mov rsi, [rsi + rax * 8]
    call band_records
    mov rdi, [T + TC.rooms]
    call toggle
.shaped:
    mov ebx, [T + TC.lead]
    inc ebx
    mov eax, ebx
    and eax, 15
    lea rdi, [T + BAND_SPANS]
    lea rdi, [rdi + rax * 8]
    mov dword [rdi], NO_SPAN
    mov dword [rdi + 4], -NO_SPAN
    cmp ebx, 1
    jl .unneeded
    cmp ebx, [nlayers]
    jge .unneeded
    lea rsi, [need_list]
    mov rsi, [rsi + rbx * 8]
    test rsi, rsi
    jz .unneeded
    mov ecx, [bands]
    mov r9d, [rsi + rcx * 4]
    shr r9d, 6
    call band_records
    mov rax, [rsi]
    cmp rax, rdx
    jae .unneeded
    shr rax, 8
    shr rdx, 8
    dec edx
    cmp r9d, edx
    cmova r9d, edx
    mov ecx, [band_halo]
    sub eax, ecx
    lea r9d, [r9 + rcx + 1]
    mov ecx, [T + TC.band_from]
    cmp eax, ecx
    cmovl eax, ecx
    mov ecx, [T + TC.band_to]
    cmp r9d, ecx
    cmovg r9d, ecx
    cmp eax, r9d
    jge .unneeded
    mov [rdi], eax
    mov [rdi + 4], r9d
.unneeded:
    mov r10d, [T + TC.live_from]
    mov r11d, [T + TC.live_to]
    mov ecx, [gap_steps]
    lea ecx, [rcx * 2 + 1]
.union:
    mov eax, ebx
    and eax, 15
    mov edx, [T + BAND_SPANS + rax * 8]
    cmp edx, r10d
    cmovl r10d, edx
    mov edx, [T + BAND_SPANS + rax * 8 + 4]
    cmp edx, r11d
    cmovg r11d, edx
    inc ebx
    dec ecx
    jnz .union
    cmp r10d, r11d
    jge .sparse
    sub r10d, [band_reach]
    add r11d, [band_reach]
    mov eax, [T + TC.lead]
    call near_room
    mov rdi, rax
    mov rsi, [T + TC.rooms]
    call widen_2
.sparse:
    mov eax, [T + TC.lead]
    add eax, [gap_steps]
    cmp eax, [nlayers]
    jge .lower
    mov [T + TC.column], eax
    call column_layer
.lower:
    dec dword [T + TC.lead]
    mov eax, [T + TC.lead]
    add eax, [gap_steps]
    jns .step
    jmp .claim
.done:
    ret

column_layer:
    mov dword [T + TC.zone_from], NO_SPAN
    mov dword [T + TC.zone_to], -NO_SPAN
    add eax, [gap_steps]
    inc eax
    cmp eax, [nlayers]
    jge .no_zone
    mov ecx, eax
    and ecx, 15
    mov edx, [T + BAND_SPANS + rcx * 8]
    mov r8d, [T + BAND_SPANS + rcx * 8 + 4]
    cmp edx, r8d
    jge .no_zone
    mov [T + TC.zone_from], edx
    mov [T + TC.zone_to], r8d
    lea rsi, [need_list]
    mov rsi, [rsi + rax * 8]
    lea rcx, [clipped_need]
    cmp byte [rcx + rax], 0
    je .open
    call stretch_0
    jmp .no_zone
.open:
    call stretch_5
.no_zone:
    mov r10d, [T + TC.live_from]
    mov r11d, [T + TC.live_to]
    mov eax, [T + TC.zone_from]
    cmp eax, r10d
    cmovl r10d, eax
    mov eax, [T + TC.zone_to]
    cmp eax, r11d
    cmovg r11d, eax
    mov eax, [T + TC.column]
    imul eax, [bands]
    add eax, [T + TC.band]
    mov rcx, [post_lists]
    lea rdx, [no_changes]
    mov [rcx + rax * 8], rdx
    mov rcx, [post_spans]
    mov dword [rcx + rax * 4], 0
    cmp r10d, r11d
    jge .quiet
    push rax
    push r10
    push r11
    call hug_model
    mov r11, [rsp]
    mov r10, [rsp + 8]
    call room_left
    mov eax, [T + TC.column]
    inc eax
    call near_room
    mov rsi, rax
    mov eax, [T + TC.column]
    dec eax
    call near_room
    mov r12, rax
    cmp dword [gap_steps], 1
    je .tight
    call gather_far
.tight:
    pop rcx
    pop rax
    movsxd rax, eax
    movsxd rcx, ecx
    shl rax, 6
    shl rcx, 6
    mov r8, [T + TC.rooms]
    lea r9, [r8 + ROOM_ZONE]
    lea r10, [r8 + ROOM_HUG]
    add r8, ROOM_LIVE
    mov r13, [T + TC.overflow]
    push r13
    push rcx
    mov rbx, NO_SPAN * 64
    mov rbp, -NO_SPAN * 64
.chunk:
    WMOVU W0, [r8 + rax]
    WMOVU W1, [r9 + rax]
    WMOVU W2, [r10 + rax]
    WOR W2, W2, [rsi + rax]
    WANDN W4, W1, [r12 + rax]
    WOR W2, W2, W4
    WOR W4, W0, W1
    WANDN W2, W2, W4
    WXOR W1, W2, W0
    WMOVU [r8 + rax], W2
%ifdef AVX2
    vptest ymm2, ymm2
%else
    vptestmq k1, zmm2, zmm2
    kortestb k1, k1
%endif
    mov rdx, NO_SPAN * 64
    cmovnz rbp, rax
    cmovnz rdx, rax
    cmp rdx, rbx
    cmovl rbx, rdx
    CHANGED 1, .same
    PUT_CHANGE 1, rax, r13
.same:
    add rax, WIDE
    cmp rax, [rsp]
    jl .chunk
    add rsp, 8
    mov qword [r13], -1
    add r13, 8
    mov [T + TC.overflow], r13
    sar rbx, 6
    sar rbp, 6
    inc ebp
    mov [T + TC.live_from], ebx
    mov [T + TC.live_to], ebp
    pop rdx
    pop rax
    mov rcx, [post_lists]
    mov [rcx + rax * 8], rdx
    cmp ebx, ebp
    jge .bare
    shl ebp, 16
    or ebp, ebx
    mov rcx, [post_spans]
    mov [rcx + rax * 4], ebp
.bare:
    mov eax, [T + TC.zone_from]
    cmp eax, [T + TC.zone_to]
    jge .quiet
    call clear_zone
.quiet:
    cmp dword [T + TC.column], 0
    je column_feet
    ret

gather_far:
    mov rdi, [T + TC.rooms]
    add rdi, ROOM_FAR
    mov ebp, [gap_steps]
    xor ebx, ebx
.pair:
    lea eax, [rbx + 1]
    add eax, [T + TC.column]
    call near_room
    mov rsi, rax
    mov eax, [T + TC.column]
    sub eax, ebx
    dec eax
    call near_room
    mov r9, rax
    movsxd rax, r10d
    movsxd rcx, r11d
    shl rax, 6
    shl rcx, 6
.chunk:
    WMOVU W0, [rsi + rax]
    WOR W0, W0, [r9 + rax]
    test ebx, ebx
    jz .first
    WOR W0, W0, [rdi + rax]
.first:
    WMOVU [rdi + rax], W0
    add rax, WIDE
    cmp rax, rcx
    jl .chunk
    inc ebx
    cmp ebx, ebp
    jb .pair
    mov rsi, rdi
    mov r12, [T + TC.rooms]
    add r12, ROOM_NEED
    ret

column_feet:
    mov rsi, [T + TC.rooms]
    add rsi, ROOM_LIVE
    mov rdi, [support_grid]
    mov eax, [T + TC.band_from]
    mov ecx, [T + TC.band_to]
    shl rax, 6
    shl rcx, 6
.copy:
    WMOVU W0, [rsi + rax]
    WMOVU [rdi + rax], W0
    add rax, WIDE
    cmp rax, rcx
    jb .copy
    cmp dword [nlayers], 2
    jb .done
    mov r10d, [T + BAND_SPANS + 8]
    mov r11d, [T + BAND_SPANS + 12]
    cmp r10d, r11d
    jge .done
    push r10
    push r11
    call hug_model
    mov rsi, [need_list + 8]
    call stretch_2
    pop rcx
    pop rax
    shl rax, 6
    shl rcx, 6
    mov rsi, [T + TC.rooms]
    lea rdx, [rsi + ROOM_HUG]
    add rsi, ROOM_ZONE
    mov rdi, [low_grid]
.low:
    WMOVU W0, [rdx + rax]
    WANDN W0, W0, [rsi + rax]
    WMOVU [rdi + rax], W0
    add rax, WIDE
    cmp rax, rcx
    jl .low
    jmp clear_zone
.done:
    ret

await_word:
    mov ecx, SPIN / 4
.spin:
    cmp [rdi], edx
    jne .changed
    pause
    dec ecx
    jnz .spin
    lock inc dword [rdi + 4]
    push rdi
    call futex_wait
    pop rdi
    lock dec dword [rdi + 4]
.changed:
    ret

tell_word:
    cmp dword [rdi + 4], 0
    jne wake_all
    ret

ring_model:
    xor edx, edx
    div dword [ring_slots]
    mov eax, edx
    imul rax, [raster_size]
    add rax, [rings]
    ret

ring_post:
    xor edx, edx
    div dword [ring_slots]
    lea eax, [rdx]
    add eax, [ring_slots]
    imul rax, [raster_size]
    add rax, [rings]
    ret

blank_raster:
    mov rax, [model_grid]
    sub rax, [raster_size]
    ret

raise_columns:
    mov ebx, [T + TC.layer]
    lea r12d, [rbx + 3]
    cmp r12d, [nlayers]
    cmova r12d, [nlayers]
.check:
    mov edx, [posts_turn]
    mov eax, [posts_ready]
    cmp eax, r12d
    jae .ready
    mov eax, 1
    xchg [posts_lock], eax
    test eax, eax
    jnz .busy
.more:
    mov ebp, [posts_ready]
    cmp ebp, [nlayers]
    jae .unlock
    lea eax, [r12 + 2]
    cmp ebp, eax
    jae .unlock
    mov eax, ebp
    sub eax, [ring_slots]
    add eax, [gap_steps]
    cmp eax, [ribs_settled]
    jge .unlock
    push r12
    call raise_post
    pop r12
    lock inc dword [posts_ready]
    jmp .more
.unlock:
    mov ebx, [ribs_settled]
    xor eax, eax
    xchg [posts_lock], eax
    lock inc dword [posts_turn]
    lea rdi, [posts_turn]
    call tell_word
    mov eax, [posts_ready]
    cmp eax, r12d
    jae .ready
    mov eax, [posts_ready]
    sub eax, [ring_slots]
    add eax, [gap_steps]
    cmp eax, ebx
    jl .check
    lea rdi, [ribs_settled]
    mov edx, ebx
    call await_word
    jmp .check
.busy:
    lea rdi, [posts_turn]
    call await_word
    jmp .check
.ready:
    mov ebx, [T + TC.layer]
    mov eax, ebx
    call ring_post
    mov [T + TC.posts], rax
    lea r8d, [rbx + 1]
    call .plane
    mov [T + TC.posts_one], rax
    lea r8d, [rbx + 2]
    call .plane
    mov [T + TC.posts_two], rax
    lea r8d, [rbx - 1]
    call .model
    mov [T + TC.beside], rax
    lea r8d, [rbx - 1]
    sub r8d, [gap_steps]
    call .model
    mov [T + TC.below], rax
    ret
.plane:
    mov eax, r8d
    cmp eax, [nlayers]
    jb ring_post
    jmp blank_raster
.model:
    mov eax, r8d
    test eax, eax
    jns ring_model
    jmp blank_raster

raise_post:
    mov r14d, [raster_stride]
    mov eax, ebp
    call ring_post
    mov r13, rax
    test ebp, ebp
    jnz .above
    mov rsi, [support_grid]
    mov rdx, [low_grid]
    xor ecx, ecx
.foot:
    WMOVU W0, [rdx + rcx]
    WANDN W0, W0, [rsi + rcx]
    WMOVU [r13 + rcx], W0
    add rcx, WIDE
    cmp rcx, [raster_size]
    jb .foot
    ret
.above:
    lea r8d, [rbp - 2]
    call raise_columns.model
    mov rsi, rax
    lea eax, [rbp - 1]
    call ring_model
    mov r12, rax
    imul ecx, ebp, LAYER_BYTES
    add rcx, [layers]
    mov [rcx - LAYER_BYTES + LAYER.raster], rax
    xor ecx, ecx
.copy:
    WMOVU W0, [rsi + rcx]
    WMOVU [r12 + rcx], W0
    add rcx, WIDE
    cmp rcx, [raster_size]
    jb .copy
    lea rsi, [shape_list]
    mov rsi, [rsi + rbp * 8 - 8]
    mov eax, [rsi]
    add rsi, rax
    mov rdi, r12
    mov rdx, -1
    call toggle
    mov eax, [bands]
    lea ebx, [rbp - 1]
    imul ebx, eax
    mov r10d, eax
    mov rdi, [support_grid]
.change:
    mov rsi, [post_lists]
    mov rsi, [rsi + rbx * 8]
    call toggle
    inc ebx
    dec r10d
    jnz .change
    mov ecx, ebp
    sub ecx, [ring_slots]
    jl .cleared
    mov r10d, [bands]
    imul ecx, r10d
    mov rsi, [post_spans]
    lea rsi, [rsi + rcx * 4]
    vpxor xmm0, xmm0, xmm0
.stale:
    movzx eax, word [rsi]
    movzx ecx, word [rsi + 2]
    add rsi, 4
    shl eax, 6
    shl ecx, 6
    jmp .stale_check
.stale_chunk:
    WMOVU [r13 + rax], W0
    add rax, WIDE
.stale_check:
    cmp rax, rcx
    jb .stale_chunk
    dec r10d
    jnz .stale
.cleared:
    lea r8d, [rbp - 1]
    sub r8d, [gap_steps]
    call raise_columns.model
    mov r11, rax
    lea eax, [rbp - 1]
    call ring_post
    mov r9, rax
    mov eax, [bands]
    imul ebp, eax
    mov ebx, eax
.band:
    mov rsi, [post_spans]
    movzx eax, word [rsi + rbp * 4]
    movzx ecx, word [rsi + rbp * 4 + 2]
    cmp eax, ecx
    jae .band_next
    shl rax, 6
    shl rcx, 6
    lea rdi, [T + RAW_X + 4096]
    push rax
    push rcx
    sub rax, r14
    and rax, -64
    add rcx, r14
.rows:
    WMOVU W0, [r9 + rax]
    WMOVU W1, [r9 + rax - 8]
    WMOVU W2, [r9 + rax + 8]
    WOR W0, W0, [r11 + rax]
    WOR W1, W1, [r11 + rax - 8]
    WOR W2, W2, [r11 + rax + 8]
%ifdef AVX2
    vpsllq ymm3, ymm0, 1
    vpsrlq ymm4, ymm0, 1
    vpsrlq ymm1, ymm1, 63
    vpsllq ymm2, ymm2, 63
    vpor ymm0, ymm0, ymm3
    vpor ymm1, ymm1, ymm4
    vpor ymm0, ymm0, ymm2
    vpor ymm0, ymm0, ymm1
%else
    vpshldq zmm3, zmm0, zmm1, 1
    vpshrdq zmm4, zmm0, zmm2, 1
    vpternlogq zmm0, zmm3, zmm4, 0xFE
%endif
    WMOVU [rdi + rax], W0
    add rax, WIDE
    cmp rax, rcx
    jl .rows
    pop rcx
    pop rax
    mov rsi, [support_grid]
    mov rdx, rdi
    sub rdx, r14
.columns:
    WMOVU W0, [rdi + rax]
    WOR W0, W0, [rdx + rax]
    lea r8, [rdi + rax]
    WOR W0, W0, [r8 + r14]
    WOR W0, W0, [r12 + rax]
    WAND W0, W0, [rsi + rax]
    WMOVU [r13 + rax], W0
    add rax, WIDE
    cmp rax, rcx
    jl .columns
.band_next:
    inc ebp
    dec ebx
    jnz .band
    ret

%macro CLAMP_RIB 5
    add r8d, [%1]
    add r9d, [%1]
    dec r9d
    imul r8d, [cell_step]
    imul r9d, [cell_step]
    mov ecx, [%2]
    imul ecx, [cell_step]
    add ecx, [T + TC.rib_row]
    mov eax, [%3]
    sub eax, [support_margin]
    cmp r9d, eax
    cmovg r9d, eax
    mov eax, [support_margin]
    cmp r8d, eax
    cmovl r8d, eax
    cmp r9d, r8d
    jle %5
    cmp ecx, eax
    jl %5
    mov eax, [%4]
    sub eax, [support_margin]
    cmp ecx, eax
    jg %5
%endmacro

phase_ribs:
    mov eax, 1
    lock xadd [next_rib], eax
    cmp eax, [nlayers]
    jae .done
    mov [T + TC.layer], eax
    call raise_columns
    call trace_ribs
    jmp phase_ribs
.done:
    ret

trace_ribs:
    mov r14d, [raster_stride]
    mov ebx, [T + TC.layer]
    mov rdi, [T + TC.overflow]
    mov rax, rdi
    sub rax, T
    mov rcx, THREAD_BYTES - RIB_ROOM
    cmp rax, rcx
    ja too_complex
    mov [T + TC.rib_out], rdi
    imul r12, rbx, LAYER_BYTES
    add r12, [layers]
    mov [r12 + LAYER.ribs], rdi
    mov eax, [rib_pitch]
    mov [T + TC.rib_pitch], eax
    test ebx, ebx
    jnz .planned
    vmovsd xmm0, [width_inner]
    vsubsd xmm0, xmm0, [first_loss]
    vmulsd xmm0, xmm0, [units]
    vcvtsd2si eax, xmm0
    mov [T + TC.rib_pitch], eax
    push qword [T + TC.posts]
    push qword [T + TC.posts_one]
    mov rax, [low_grid]
    mov [T + TC.posts], rax
    call blank_raster
    mov [T + TC.posts_one], rax
    mov dword [T + TC.row_from], 0
    mov eax, [raster_rows]
    mov [T + TC.row_to], eax
    mov dword [T + TC.rib_kind], ROLE_LOW
    call trace_along
    pop qword [T + TC.posts_one]
    pop qword [T + TC.posts]
.planned:
    mov rax, [T + TC.rib_out]
    mov [r12 + LAYER.upper], rax
    mov eax, NO_SPAN
    xor edx, edx
    mov ecx, [bands]
    mov r8d, ebx
    imul r8d, ecx
    mov rsi, [post_spans]
    lea rsi, [rsi + r8 * 4]
.span:
    movzx r8d, word [rsi]
    movzx r9d, word [rsi + 2]
    add rsi, 4
    cmp r8d, r9d
    jae .span_next
    cmp r8d, eax
    cmovb eax, r8d
    cmp r9d, edx
    cmova edx, r9d
.span_next:
    dec ecx
    jnz .span
    cmp eax, edx
    jb .some
    mov rax, [T + TC.rib_out]
    mov [r12 + LAYER.body], rax
    jmp .finish
.some:
    shl eax, 6
    shl edx, 6
    mov ecx, edx
    xor edx, edx
    div r14d
    mov [T + TC.row_from], eax
    lea eax, [rcx + r14 - 1]
    xor edx, edx
    div r14d
    cmp eax, [raster_rows]
    cmova eax, [raster_rows]
    mov [T + TC.row_to], eax
    test ebx, 1
    jnz .across
    mov dword [T + TC.rib_kind], ROLE_INTERFACE
    call trace_along
    mov rax, [T + TC.rib_out]
    mov [r12 + LAYER.body], rax
    mov dword [T + TC.rib_kind], ROLE_SUPPORT
    mov eax, [T + TC.rib_pitch]
    lea ecx, [rax * 2]
    test ebx, ebx
    cmovnz eax, ecx
    mov [T + TC.rib_pitch], eax
    call trace_along
    jmp .finish
.across:
    call trace_across
.finish:
    push rbx
    push r12
    call extra_ribs
    pop r12
    mov rax, [T + TC.rib_out]
    mov [T + TC.overflow], rax
    mov qword [r12 + LAYER.upper], 0
    mov qword [r12 + LAYER.body], 0
    cmp dword [T + TC.layer], 0
    je .posts
    cmp dword [r12 + LAYER.grounded], 0
    jne .posts
    mov rsi, [T + TC.beside]
    mov rdx, [model_grid]
    sub rdx, [raster_size]
    call save_changes
    mov [r12 + LAYER.upper], rax
.posts:
    mov rax, [r12 + LAYER.ribs]
    cmp rax, [r12 + LAYER.limit]
    jne .save
    cmp dword [T + TC.layer], 0
    jne .publish
.save:
    mov rsi, [T + TC.posts]
    mov rdx, [model_grid]
    sub rdx, [raster_size]
    call save_changes
    mov [r12 + LAYER.body], rax
.publish:
    pop rbx
    lea rcx, [ribs_traced]
    mov eax, 1
    xchg [rcx + rbx], al
settle_ribs:
    mov eax, 1
    xchg [rib_lock], eax
    test eax, eax
    jnz .left
.next:
    mov ebx, [ribs_settled]
    cmp ebx, [nlayers]
    jae .unlock
    lea rcx, [ribs_traced]
    cmp byte [rcx + rbx], 0
    je .unlock
    call ground_ribs
    lock inc dword [ribs_settled]
    jmp .next
.unlock:
    xor eax, eax
    xchg [rib_lock], eax
    mov ebx, [ribs_settled]
    cmp ebx, [nlayers]
    jae .told
    lea rcx, [ribs_traced]
    cmp byte [rcx + rbx], 0
    jne settle_ribs
.told:
    lea rdi, [ribs_settled]
    jmp tell_word
.left:
    ret

load_rasters:
    imul r12d, [T + TC.layer], LAYER_BYTES
    add r12, [layers]
    mov rsi, [r12 + LAYER.upper]
    test rsi, rsi
    jz .posts
    mov rdi, [model_grid]
    call .restore
    mov [r12 - LAYER_BYTES + LAYER.raster], rdi
.posts:
    mov rsi, [r12 + LAYER.body]
    test rsi, rsi
    jz .done
    mov rdi, [need_grid]
    call .restore
    mov [T + TC.posts], rdi
.done:
    ret
.restore:
    mov ecx, [T + TC.tid]
    imul rcx, [raster_size]
    add rdi, rcx
    mov edx, [rsi]
    add rsi, rdx
    mov rcx, [raster_size]
    shr rcx, 3
    xor eax, eax
    mov r8, rdi
    rep stosq
    mov rdi, r8
    mov rdx, -1
    jmp toggle

trace_along:
    push rbx
    push r12
    mov eax, [T + TC.row_from]
    imul eax, [cell_step]
    sub eax, [cell_half]
    jns .above_edge
    xor eax, eax
.above_edge:
    mov ecx, [T + TC.rib_pitch]
    lea eax, [rax + rcx - 1]
    xor edx, edx
    div ecx
    mov [T + TC.rib_line], eax
.row:
    mov eax, [T + TC.rib_line]
    mov ecx, eax
    and ecx, 1
    mov [T + TC.light], ecx
    imul eax, [T + TC.rib_pitch]
    mov [T + TC.rib_row], eax
    add eax, [cell_half]
    xor edx, edx
    mov ecx, [cell_step]
    div ecx
    mov ebp, eax
    cmp ebp, [T + TC.row_to]
    jae .done
    imul eax, r14d
    mov r9, [T + TC.posts]
    mov rsi, [T + TC.posts_one]
    mov rdi, [T + TC.posts_two]
    add r9, rax
    add rsi, rax
    add rdi, rax
    xor ebx, ebx
    xor r10d, r10d
    vpxor xmm3, xmm3, xmm3
    vpcmpeqd ymm7, ymm7, ymm7
%ifndef AVX2
    vpternlogd zmm7, zmm7, zmm7, 0xFF
%endif
    cmp dword [T + TC.rib_kind], ROLE_SUPPORT
    jne .chunk
    vpxor xmm7, xmm7, xmm7
.chunk:
    WMOVU W0, [r9 + rbx]
    WMOVU W1, [rsi + rbx]
%ifdef AVX2
    vpand ymm1, ymm1, [rdi + rbx]
    vpxor ymm1, ymm1, ymm7
%else
    vpternlogq zmm1, zmm7, [rdi + rbx], 0x6C
%endif
    WAND W0, W0, W1
    lea eax, [rbx + WIDE]
    cmp eax, r14d
    jb .whole
    WAND W0, W0, [row_tail]
.whole:
%ifdef AVX2
    vperm2i128 ymm2, ymm3, ymm0, 0x21
    vpalignr ymm2, ymm0, ymm2, 8
    vpsrlq ymm2, ymm2, 63
    vpsllq ymm4, ymm0, 1
    vpor ymm2, ymm2, ymm4
%else
    valignq zmm2, zmm0, zmm3, 7
    vpshldq zmm2, zmm0, zmm2, 1
%endif
    WMOVA W3, W0
    WXOR W2, W2, W0
    CHANGED 2, .chunk_next
    WMOVU [T + SCRATCH], W2
%ifdef AVX2
    vpxor xmm4, xmm4, xmm4
    vpcmpeqq ymm4, ymm4, ymm2
    vmovmskpd edx, ymm4
    xor edx, 15
%else
    kmovb edx, k2
%endif
.word:
    tzcnt ecx, edx
    blsr edx, edx
    mov rax, [T + SCRATCH + rcx * 8]
    shl ecx, 6
    lea ecx, [rcx + rbx * 8]
.bit:
    tzcnt r8, rax
    add r8d, ecx
    mov [T + RAW_SRC + r10 * 4], r8d
    inc r10d
    blsr rax, rax
    jnz .bit
    test edx, edx
    jnz .word
.chunk_next:
    add ebx, WIDE
    cmp ebx, r14d
    jb .chunk
    xor ebx, ebx
    mov r12d, r10d
.pair:
    cmp ebx, r12d
    jae .row_next
    mov r8d, [T + RAW_SRC + rbx * 4]
    mov r9d, [T + RAW_SRC + rbx * 4 + 4]
    add ebx, 2
    call along_rib
    jmp .pair
.row_next:
    inc dword [T + TC.rib_line]
    jmp .row
.done:
    pop r12
    pop rbx
    ret

along_rib:
    mov edx, r9d
    sub edx, r8d
    lea eax, [rdx - 1]
    imul eax, [cell_step]
    cmp eax, 30000
    jb .drop
    mov r11d, [T + TC.rib_kind]
    cmp r11d, ROLE_SUPPORT
    jne .valid
    cmp eax, 100000
    jb .drop
    cmp dword [T + TC.layer], 0
    je .valid
    cmp dword [T + TC.light], 0
    je .valid
    shr edx, 1
    add edx, r8d
    push rdx
    mov eax, [T + TC.rib_pitch]
    add eax, [cell_half]
    xor edx, edx
    mov ecx, [cell_step]
    div ecx
    pop rdx
    mov ecx, ebp
    sub ecx, eax
    imul ecx, r14d
    mov esi, ebp
    add esi, eax
    imul esi, r14d
    mov eax, edx
    shr eax, 6
    mov rdi, [T + TC.posts]
    lea rdi, [rdi + rax * 8]
    mov rax, [rdi + rcx]
    and rax, [rdi + rsi]
    bt rax, rdx
    jc .drop
.valid:
    CLAMP_RIB raster_x, raster_y, bed_limit, bed_limit + 4, .drop
    mov rsi, [T + TC.rib_out]
    mov [rsi], r8d
    mov [rsi + 4], r9d
    mov [rsi + 8], ecx
    mov [rsi + 12], r11d
    add rsi, 16
    mov [T + TC.rib_out], rsi
.drop:
    ret

%define ROW_RIBS (RAW_Y + 0)
%define ROW_BODY (RAW_Y + 512)
%define ROW_TOUCH (RAW_Y + 1024)
%define ROW_STAND (RAW_Y + 1536)
%define ROW_START (RAW_Y + 4096)
%define BODY_START (RAW_Y + 16384)
%define RIB_LIST E_X
%define BODY_LIST E_Y
%define RIB_COUNT E_CS
%define BODY_COUNT E_CN

%macro COLUMN_EVENTS 5
    mov rax, [T + SCRATCH + %1 + rdx * 8]
    test rax, rax
    jz %%none
    mov dword [T + TC.rib_kind], %5
%%bit:
    tzcnt rcx, rax
    mov r11, [T + SCRATCH + %2 + rdx * 8]
    lea r8d, [r13 + rcx]
    bt r11, rcx
    jnc %%ended
    mov [T + %3 + r8 * 4], ebp
    jmp %%next
%%ended:
    push rax
    push rdx
    mov edx, r8d
    mov r8d, [T + %3 + r8 * 4]
    mov r9d, ebp
    lea rdi, [T + %4]
    call across_rib
    pop rdx
    pop rax
%%next:
    blsr rax, rax
    jnz %%bit
%%none:
%endmacro

trace_across:
    push rbx
    push r12
    lea rdi, [T + ROW_RIBS]
    mov ecx, 2048 / 8
    xor eax, eax
    rep stosq
    lea rdi, [T + RIB_COUNT]
    mov ecx, [rib_lines]
    rep stosd
    lea rdi, [T + BODY_COUNT]
    mov ecx, [rib_lines]
    rep stosd
    lea rax, [T + RIB_LIST]
    mov [T + TC.zone_low], rax
    lea rax, [T + BODY_LIST]
    mov [T + TC.zone_high], rax
    mov ebp, [T + TC.row_from]
.row:
    mov eax, ebp
    imul eax, r14d
    mov r9, [T + TC.posts]
    mov rsi, [T + TC.posts_one]
    mov rdi, [T + TC.posts_two]
    add r9, rax
    add rsi, rax
    add rdi, rax
    xor ebx, ebx
.chunk:
    WMOVU W0, [r9 + rbx]
    WMOVU W8, [T + ROW_RIBS + rbx]
    WMOVU W9, [T + ROW_BODY + rbx]
    WOR W1, W8, W9
    WOR W1, W1, W0
    CHANGED 1, .chunk_next
    WMOVU W1, [rsi + rbx]
    WAND W1, W1, [rdi + rbx]
    WAND W2, W0, W1
    WANDN W1, W1, W0
    lea r11, [rib_columns]
    WAND W1, W1, [r11 + rbx]
    lea r11, [body_columns]
    WAND W2, W2, [r11 + rbx]
    WMOVU [T + ROW_RIBS + rbx], W1
    WMOVU [T + ROW_BODY + rbx], W2
    WXOR W8, W8, W1
    WXOR W9, W9, W2
    WOR W0, W8, W9
    CHANGED 0, .chunk_next
    WMOVU [T + SCRATCH], W8
    WMOVU [T + SCRATCH + 64], W1
    WMOVU [T + SCRATCH + 128], W9
    WMOVU [T + SCRATCH + 192], W2
    push r9
    push rsi
    push rdi
    xor edx, edx
.word:
    mov r13d, edx
    shl r13d, 6
    lea r13d, [r13 + rbx * 8]
    COLUMN_EVENTS 0, 64, ROW_START, RIB_COUNT, ROLE_INTERFACE
    COLUMN_EVENTS 128, 192, BODY_START, BODY_COUNT, ROLE_SUPPORT
    inc edx
    cmp edx, WIDE / 8
    jb .word
    pop rdi
    pop rsi
    pop r9
.chunk_next:
    add ebx, WIDE
    cmp ebx, r14d
    jb .chunk
    inc ebp
    cmp ebp, [raster_rows]
    jae .traced
    cmp ebp, [T + TC.row_to]
    jbe .row
.traced:
    pop r12
    lea rdi, [T + RIB_COUNT]
    lea rsi, [T + RIB_LIST]
    mov r8, [T + TC.zone_low]
    call place_ribs
    mov rax, [T + TC.rib_out]
    mov [r12 + LAYER.body], rax
    lea rdi, [T + BODY_COUNT]
    lea rsi, [T + BODY_LIST]
    mov r8, [T + TC.zone_high]
    call place_ribs
    pop rbx
    ret

place_ribs:
    mov r9, [T + TC.rib_out]
    xor ecx, ecx
.prefix:
    mov eax, [rdi + rcx * 4]
    mov [rdi + rcx * 4], r9d
    shl eax, 4
    add r9, rax
    inc ecx
    cmp ecx, [rib_lines]
    jb .prefix
    mov rdx, [T + TC.rib_out]
    mov [T + TC.rib_out], r9
    mov r9d, edx
.rib:
    cmp rsi, r8
    jae .done
    vmovdqu xmm0, [rsi]
    mov eax, [rsi + 12]
    mov ecx, eax
    shr ecx, 8
    and ecx, 0xFFFF
    and eax, 1 << SURE | 15
    mov r10d, [rdi + rcx * 4]
    lea r11d, [r10 + 16]
    mov [rdi + rcx * 4], r11d
    sub r10d, r9d
    vmovdqu [rdx + r10], xmm0
    mov [rdx + r10 + 12], eax
    add rsi, 16
    jmp .rib
.done:
    ret

across_rib:
    mov eax, r9d
    sub eax, r8d
    lea ecx, [rax - 1]
    imul ecx, [cell_step]
    cmp ecx, 30000
    jb .drop
    movzx r11d, word [rib_index + rdx * 2]
    cmp dword [T + TC.rib_kind], ROLE_SUPPORT
    jne .valid
    cmp ecx, 100000
    jb .drop
    test r11d, 2
    jz .valid
    shr eax, 1
    add eax, r8d
    imul eax, r14d
    mov rsi, [T + TC.posts]
    add rsi, rax
    push rdx
    mov eax, [T + TC.rib_pitch]
    add eax, eax
    add eax, [cell_half]
    xor edx, edx
    mov ecx, [cell_step]
    div ecx
    pop rdx
    mov ecx, edx
    sub ecx, eax
    add eax, edx
    bt [rsi], ecx
    jnc .valid
    bt [rsi], eax
    jc .drop
.valid:
    mov eax, r11d
    imul eax, [T + TC.rib_pitch]
    mov [T + TC.rib_row], eax
    push r8
    push r9
    CLAMP_RIB raster_y, raster_x, bed_limit + 4, bed_limit, .drop_two
    inc dword [rdi + r11 * 4]
    lea rax, [T + TC.zone_low]
    lea rsi, [T + TC.zone_high]
    cmp dword [T + TC.rib_kind], ROLE_SUPPORT
    cmovne rsi, rax
    mov rdi, rsi
    mov rsi, [rdi]
    add qword [rdi], 16
    mov [rsi], r8d
    mov [rsi + 4], r9d
    mov [rsi + 8], ecx
    add rsp, 16
    shl r11d, 8
    or r11d, [T + TC.rib_kind]
    mov [rsi + 12], r11d
.drop:
    ret
.drop_two:
    add rsp, 16
    ret

extra_ribs:
    push r12
    call .recess
    pop rbx
    mov rax, [T + TC.rib_out]
    mov [rbx + LAYER.limit], rax
    mov rcx, [rbx + LAYER.ribs]
    cmp rcx, rax
    je .done
    cmp dword [rcx + 12], ROLE_LOW
    jae .count_low
    cmp dword [rax - 4], ROLE_LOW
    jb .test_layer
.count_low:
    lock inc dword [low_layer]
.test_layer:
    cmp dword [gap_steps], 1
    jne .done
    mov ebp, [T + TC.layer]
    test ebp, ebp
    jz .done
    mov r12, rbx
    mov rbx, [r12 + LAYER.ribs]
    mov eax, [cell_step]
    cmp eax, [support_margin]
    sbb r14, r14
.test:
    cmp rbx, [r12 + LAYER.limit]
    jae .done
    cmp dword [rbx + 12], ROLE_LOW
    jae .done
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
    mov rsi, [rcx + LAYER.raster - LAYER_BYTES]
    mov r10, [T + TC.posts]
    mov r8, [rcx + LAYER.raster]
    mov r9, [rcx + LAYER.raster - 2 * LAYER_BYTES]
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
    mov rsi, [T + TC.rib_out]
    mov [rsi], r10d
    mov [rsi + 4], edx
    mov [rsi + 8], ecx
    mov [rsi + 12], r11d
    add qword [T + TC.rib_out], 16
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
    imul eax, LAYER_BYTES
    add rax, [layers]
    mov rdi, [rax + LAYER.raster]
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
    mov ebp, ebx
    test ebp, ebp
    jz .done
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
    imul eax, ebp, LAYER_BYTES
    add r12, rax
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
.done:
    ret
