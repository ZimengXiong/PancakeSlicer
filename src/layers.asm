phase_contours:
    mov eax, 1
    lock xadd [next_contour], eax
    cmp eax, [nlayers]
    jae .done
    lea rcx, [layer_order]
    mov eax, [rcx + rax * 4]
    mov [T + TC.layer], eax
    call contour_layer
    call finish_contour
    jmp phase_contours
.done:
    ret

%macro PARAM 2
    mov rax, [%2]
    mov [T + TC.%1], rax
%endmacro

reserve:
    cmp dword [T + TC.loose], 0
    jne .spill
    mov rdi, [T + TC.persist]
    lea rdx, [rdi + rcx]
    cmp rdx, [T + TC.persist_end]
    ja .block
    mov [T + TC.persist], rdx
    ret
.block:
    cmp ecx, BLOCK_BYTES
    ja .spill
    push rcx
    push rsi
    call take_block
    pop rsi
    pop rcx
    jnc reserve
.spill:
    mov rdi, [T + TC.overflow]
    lea rdx, [rdi + rcx]
    mov [T + TC.overflow], rdx
    sub rdx, T
    mov rax, THREAD_BYTES - 67108864
    cmp rdx, rax
    ja too_complex
    ret

take_block:
    mov rax, [T + TC.allocation]
    cmp dword [rax + LAYER.held], HELD_BLOCKS
    jae .none
    lea rdi, [free_blocks]
    xor edx, edx
.word:
    mov rcx, [rdi + rdx * 8]
    test rcx, rcx
    jnz .some
    inc edx
    cmp edx, KEEP_BLOCKS / 64
    jb .word
.none:
    stc
    ret
.some:
    tzcnt rcx, rcx
    lock btr qword [rdi + rdx * 8], rcx
    jnc .word
    shl edx, 6
    add edx, ecx
    push rax
    push rdx
    mov ecx, [T + TC.block]
    call drop_block
    pop rdx
    pop rax
    mov [T + TC.block], edx
    lea rcx, [block_uses]
    mov dword [rcx + rdx * 4], 2
    mov ecx, [rax + LAYER.held]
    mov [rax + LAYER.blocks + rcx * 2], dx
    inc dword [rax + LAYER.held]
    imul rdx, rdx, BLOCK_BYTES
    add rdx, [keep]
    mov [T + TC.persist], rdx
    add rdx, BLOCK_BYTES
    mov [T + TC.persist_end], rdx
    clc
    ret

hold_block:
    mov [T + TC.allocation], rax
    mov dword [T + TC.loose], 0
    mov ecx, [T + TC.block]
    test ecx, ecx
    js .done
    mov edx, [rax + LAYER.held]
    cmp edx, HELD_BLOCKS
    jae .spill
    mov [rax + LAYER.blocks + rdx * 2], cx
    inc dword [rax + LAYER.held]
    lea rdx, [block_uses]
    lock inc dword [rdx + rcx * 4]
.done:
    ret
.spill:
    mov dword [T + TC.loose], 1
    ret

drop_block:
    test ecx, ecx
    js .done
    lea rdx, [block_uses]
    lock dec dword [rdx + rcx * 4]
    jnz .done
    mov edx, ecx
    shr edx, 6
    and ecx, 63
    lea rdi, [free_blocks]
    lock bts qword [rdi + rdx * 8], rcx
.done:
    ret

persist_array:
    mov ecx, edx
    lea ecx, [rcx * 4 + 127]
    and ecx, -64
    call reserve
    mov rax, rdi
    add ecx, ecx
    shr ecx, 3
    COPY_WORDS
    ret

contour_layer:
    TRACE 1
    imul eax, [T + TC.layer], LAYER_BYTES
    add rax, [layers]
    call hold_block
    call chain_layer
    mov dword [T + TC.normalizing], 1
    PARAM eps, base_eps
    PARAM eps2, base_eps2
    PARAM min_area, base_area
    SIMPLIFY setA
    mov qword [T + TC.grow], 0
    lea rbx, [T + TC.setA]
    cmp dword [rbx + SET.nc], 0
    je .keep
    mov rsi, rbx
    lea rdi, [T + TC.setE]
    mov dword [T + TC.track], 0
    mov dword [T + TC.lazy], 1
    vxorpd xmm0, xmm0, xmm0
    call offset
    mov dword [T + TC.lazy], 0
    lea rbx, [T + TC.setA]
    mov eax, [T + TC.nev]
    dec eax
    or eax, [T + TC.dropped]
    jz .keep
    lea rbx, [T + TC.setE]
    cmp dword [T + TC.normalizing], 3
    je .keep
    cmp dword [T + TC.nev], 1
    je .keep
    lea rsi, [T + TC.setA]
    mov rdi, rbx
    vmovsd xmm0, [base_grow]
    vmovsd [T + TC.grow], xmm0
    vxorpd xmm0, xmm0, [sign_both]
    call offset
    lea rbx, [T + TC.setE]
.keep:
    mov dword [T + TC.normalizing], 0
    mov r12d, [T + TC.layer]
    imul r12d, r12d, LAYER_BYTES
    add r12, [layers]
    mov rax, [T + TC.grow]
    mov [r12 + LAYER.grow], rax
    mov eax, [rbx + SET.nc]
    mov [r12 + LAYER.nc], eax
    mov eax, [rbx + SET.ns]
    mov [r12 + LAYER.ns], eax
%macro PERSIST 4
    mov rsi, [%3 + SET.%2]
    mov edx, [%3 + SET.%4]
    call persist_array
    mov [r12 + LAYER.%1], rax
%endmacro
    PERSIST x, x, rbx, ns
    PERSIST y, y, rbx, ns
    PERSIST cs, cs, rbx, nc
    PERSIST cn, cn, rbx, nc
    cmp dword [shell_only], 0
    jne .prepared
    mov rsi, rbx
    push rbx
    push r12
    xor eax, eax
    call hatch_keep
    pop r12
    pop rbx
    mov [r12 + LAYER.h0], rax
    push r12
    mov rsi, rbx
    mov eax, 1
    call hatch_keep
    pop r12
    mov [r12 + LAYER.h1], rax
    cmp dword [pattern], 2
    jne .prepared
    mov dword [T + TC.pass], 2
%assign orientation 2
%rep 2
    push r12
    mov rsi, r12
    mov eax, orientation
    call hatch_keep
    pop r12
    mov [r12 + LAYER.wave2 + (orientation - 2) * 8], rax
%assign orientation orientation + 1
%endrep
    mov dword [T + TC.pass], 0
.prepared:
    call outer_layer
    jmp rasterize
outer_layer:
    mov dword [T + TC.npath], 0
    mov dword [T + TC.npoint], 0
    mov eax, [T + TC.layer]
    imul eax, eax, LAYER_BYTES
    add rax, [layers]
    lea rbx, [T + TC.setB]
%macro TAKE 2
    mov %2, [rax + LAYER.%1]
    mov [rbx + SET.%1], %2
%endmacro
    TAKE x, rcx
    TAKE y, rcx
    TAKE cs, rcx
    TAKE cn, rcx
    TAKE nc, ecx
    TAKE ns, ecx
    mov rcx, [rax + LAYER.grow]
    mov [T + TC.grow], rcx

    vmovsd xmm0, [T + TC.grow]
    vmulsd xmm1, xmm0, [two]
    vmovsd [T + TC.md_deduct], xmm1
    vmovsd xmm1, [step_first]
    vmulsd xmm1, xmm1, [units]
    vaddsd xmm0, xmm0, xmm1
    vmovsd [T + TC.save + 128], xmm0
    vmulsd xmm1, xmm1, [half]
    vmaxsd xmm1, xmm1, [margin_wall]
    vmovsd [T + TC.save + 136], xmm1
    PARAM md_min, thin_least
    mov dword [T + TC.med_role], ROLE_OUTER
    lea r12, [T + TC.setN0]
    call shrink
    push r12
    mov r13, r12
    mov r12d, [T + TC.layer]
    imul r12d, r12d, LAYER_BYTES
    add r12, [layers]
    mov eax, [r13 + SET.nc]
    mov [r12 + LAYER.onc], eax
    mov ecx, [r13 + SET.ns]
    mov [r12 + LAYER.ons], ecx
    test eax, eax
    jz .no_outer_set
    PERSIST ox, x, r13, ns
    PERSIST oy, y, r13, ns
    PERSIST ocs, cs, r13, nc
    PERSIST ocn, cn, r13, nc
.no_outer_set:
    mov r8d, [T + TC.npath]
    mov r9d, [T + TC.npoint]
    mov [r12 + LAYER.onpath], r8d
    mov [r12 + LAYER.onpoint], r9d
    test r8d, r8d
    jz .no_outer_med
    lea eax, [r9 + r9 * 2]
    lea ecx, [rax + r8 * 4]
    lea ecx, [rcx * 4 + 127]
    and ecx, -64
    call reserve
    mov [r12 + LAYER.om_ptr], rdi
%macro PUT_WORDS 2
    mov ecx, %2
    lea rsi, [T + %1]
    lea r10, [rdi + rcx * 4]
    COPY_WORDS
    mov rdi, r10
%endmacro
    PUT_WORDS PV_X, r9d
    PUT_WORDS PV_Y, r9d
    PUT_WORDS PV_W, r9d
    PUT_WORDS PA_S, r8d
    PUT_WORDS PA_C, r8d
    PUT_WORDS PA_R, r8d
    PUT_WORDS PA_W, r8d
.no_outer_med:
    pop r12
    mov rsi, r12
    mov ecx, ROLE_OUTER
    push r12
    call add_loops
    pop r12
    ret

load_outer:
    mov eax, [T + TC.layer]
    imul eax, eax, LAYER_BYTES
    add rax, [layers]
    lea r12, [T + TC.setB]
    mov rcx, [rax + LAYER.ox]
    mov [r12 + SET.x], rcx
    mov rcx, [rax + LAYER.oy]
    mov [r12 + SET.y], rcx
    mov rcx, [rax + LAYER.ocs]
    mov [r12 + SET.cs], rcx
    mov rcx, [rax + LAYER.ocn]
    mov [r12 + SET.cn], rcx
    mov ecx, [rax + LAYER.onc]
    mov [r12 + SET.nc], ecx
    mov ecx, [rax + LAYER.ons]
    mov [r12 + SET.ns], ecx
    mov r8d, [rax + LAYER.onpath]
    mov r9d, [rax + LAYER.onpoint]
    mov [T + TC.npath], r8d
    mov [T + TC.npoint], r9d
    test r8d, r8d
    jz .no_med
    mov rsi, [rax + LAYER.om_ptr]
    lea rdi, [T + PA_SPLIT]
    mov ecx, r8d
    xor eax, eax
    rep stosb
%macro GET_WORDS 2
    mov ecx, %2
    lea rdi, [T + %1]
    lea r10, [rsi + rcx * 4]
    COPY_WORDS
    mov rsi, r10
%endmacro
    GET_WORDS PV_X, r9d
    GET_WORDS PV_Y, r9d
    GET_WORDS PV_W, r9d
    GET_WORDS PA_S, r8d
    GET_WORDS PA_C, r8d
    GET_WORDS PA_R, r8d
    GET_WORDS PA_W, r8d
.no_med:
    cmp dword [r12 + SET.nc], 0
    je .done
    mov rsi, r12
    mov ecx, ROLE_OUTER
    push r12
    call add_loops
    pop r12
.done:
    ret

inner_walls:
    PARAM md_min, gap_least
    mov dword [T + TC.med_role], ROLE_GAP
    vmovsd xmm2, [space_outer]
    vmovsd xmm1, [step_second]
    cmp dword [T + TC.layer], 0
    jne .regular
    vaddsd xmm2, xmm2, [first_spacing]
    vaddsd xmm1, xmm1, [first_spacing]
.regular:
    mov dword [T + TC.save + 144], 1
.wall:
    mov eax, [T + TC.save + 144]
    cmp eax, [opt_walls]
    jae .done
    inc dword [T + TC.save + 144]
    vmulsd xmm1, xmm1, [units]
    vmovsd [T + TC.save + 128], xmm1
    vmulsd xmm2, xmm2, [units]
    vmovsd [T + TC.md_deduct], xmm2
    PARAM save + 136, margin_wall
    mov rbx, r12
    mov [T + TC.parent], rbx
    call other_set
    call shrink
    call reject_collapsed
    mov rsi, r12
    mov ecx, ROLE_INNER
    push r12
    call add_loops
    pop r12
    vmovsd xmm1, [space_inner]
    cmp dword [T + TC.layer], 0
    jne .inner
    vaddsd xmm1, xmm1, [first_spacing]
.inner:
    vmovapd xmm2, xmm1
    jmp .wall
.done:
    ret

path_layer:
    call load_outer
    call inner_walls
    cmp dword [shell_only], 0
    je .core
    call load_bridge
    jmp .finish
.core:
    vmulsd xmm2, xmm2, [units]
    vmovsd [T + TC.md_deduct], xmm2
    vmovsd xmm1, [step_fill]
    cmp dword [T + TC.layer], 0
    jne .regular
    vmovsd xmm0, [first_spacing]
    vmulsd xmm0, xmm0, [half]
    vaddsd xmm1, xmm1, xmm0
.regular:
    vmulsd xmm1, xmm1, [units]
    vmovsd [T + TC.save + 128], xmm1
    PARAM save + 136, margin_fill
    mov rbx, r12
    call other_set
    call shrink
    mov [T + TC.core], r12
    call load_bridge
    mov rsi, [T + TC.core]
    call fill
.finish:
    cmp dword [T + TC.grounded], 0
    jne .backed
    call mark_overhangs
    cmp dword [supports], 0
    jne .backed
    mov eax, [T + TC.layer]
    dec eax
    call release_raster
.backed:
    call adhesion
    jmp support_paths

load_bridge:
    mov eax, [T + TC.layer]
    test eax, eax
    jnz .nonzero
    mov dword [T + TC.direction], 0
    mov dword [T + TC.grounded], 1
    ret
.nonzero:
    imul eax, eax, LAYER_BYTES
    add rax, [layers]
    mov ecx, [rax + LAYER.dir]
    mov [T + TC.direction], ecx
    mov ecx, [rax + LAYER.grounded]
    mov [T + TC.grounded], ecx
    mov r13d, [rax + LAYER.score]
    ret

need_map:
    mov edi, [T + TC.tid]
    cmp dword [supports], 0
    je .shared
    lea edi, [rdi * 2 + 4]
    cmp eax, 1
    cmove edi, eax
.shared:
    imul rdi, [raster_size]
    add rdi, [need_grid]
    ret

%ifdef AVX2
%define NEED_BLOCK 32
%macro CLEAR_NEED 1
    vmovdqu %1, ymm0
%endmacro
%else
%define NEED_BLOCK 64
%macro CLEAR_NEED 1
    vmovdqu64 %1, zmm0
%endmacro
%endif

need_task:
    TRACE 2
    call need_layer
    cmp dword [supports], 0
    jne seed_columns
    mov ecx, [T + TC.needs]
    test ecx, ecx
    jz .backed
    call clear_needs
    jmp .released
.backed:
    mov eax, [T + TC.layer]
    dec eax
    call release_raster
.released:
    mov eax, [T + TC.layer]
    call release_raster
    mov ecx, [gap_steps]
    cmp ecx, 1
    je .done
    mov eax, [T + TC.layer]
    sub eax, ecx
    jns release_raster
.done:
    ret

clear_needs:
    mov rsi, [T + TC.map]
    ZERO64
.clean:
    mov eax, [T + NEED_LIST + rcx * 4 - 4]
    CLEAR_NEED [rsi + rax]
    dec ecx
    jnz .clean
    ret

arrive:
    cmp eax, [nlayers]
    jae .done
    mov ecx, 1
    mov edx, [gap_steps]
    cmp edx, 1
    je .two
    cmp eax, edx
    sbb ecx, -1
.two:
    imul r8d, eax, LAYER_BYTES
    add r8, [layers]
    mov edx, 1
    lock xadd [r8 + LAYER.arrived], edx
    cmp edx, ecx
    jne .done
    mov [T + TC.layer], eax
    call need_task
    jmp publish_layer
.done:
    ret

finish_contour:
    mov eax, [T + TC.layer]
    push rax
    test eax, eax
    jnz .above_bed
    call publish_layer
    jmp .next
.above_bed:
    call arrive
.next:
    mov eax, [rsp]
    inc eax
    call arrive
    pop rax
    mov ecx, [gap_steps]
    cmp ecx, 1
    je .done
    add eax, ecx
    jmp arrive
.done:
    ret

release_raster:
    imul eax, eax, LAYER_BYTES
    add rax, [layers]
    lock dec dword [rax + LAYER.uses]
    jnz .done
    mov ecx, [rax + LAYER.slot]
    mov eax, ecx
    shr eax, 6
    and ecx, 63
    lea rdx, [free_rasters]
    lock bts qword [rdx + rax * 8], rcx
.done:
    ret

take_slot:
    xor eax, eax
.word:
    mov rcx, [rdx + rax * 8]
    test rcx, rcx
    jnz .some
    inc eax
    cmp eax, MAX_LAYERS / 64
    jb .word
    pause
    jmp take_slot
.some:
    tzcnt rcx, rcx
    lock btr qword [rdx + rax * 8], rcx
    jnc take_slot
    shl eax, 6
    add eax, ecx
    ret

settle_layer:
    mov eax, [T + TC.layer]
    lea rsi, [layer_settled]
    mov ecx, 1
    xchg [rsi + rax], cl
.advance:
    mov eax, [settled]
    cmp eax, [nlayers]
    jae .done
    cmp byte [rsi + rax], 0
    je .done
    lea ecx, [rax + 1]
    lock cmpxchg [settled], ecx
    jne .advance
    sub eax, [reach_down]
    js .advance
    imul eax, eax, LAYER_BYTES
    add rax, [layers]
    mov r8, rax
.held:
    mov eax, [r8 + LAYER.held]
    dec eax
    js .advance
    mov [r8 + LAYER.held], eax
    movzx ecx, word [r8 + LAYER.blocks + rax * 2]
    call drop_block
    jmp .held
.done:
    ret

take_raster:
    mov eax, [T + TC.layer]
    imul r12d, eax, LAYER_BYTES
    add r12, [layers]
    cmp dword [supports], 0
    jne .fixed
    mov ecx, [nlayers]
    sub ecx, eax
    xor edx, edx
    cmp edx, eax
    adc edx, 0
    cmp ecx, 2
    cmc
    adc edx, 0
    mov esi, [gap_steps]
    cmp esi, 1
    je .counted
    cmp esi, ecx
    adc edx, 0
.counted:
    mov [r12 + LAYER.uses], edx
    lea rdx, [free_rasters]
    call take_slot
    mov [r12 + LAYER.slot], eax
    mov ecx, [top_raster]
.higher:
    cmp ecx, eax
    jae .counted_top
    xchg eax, ecx
    lock cmpxchg [top_raster], ecx
    xchg eax, ecx
    jne .higher
.counted_top:
.fixed:
    mov rdi, [raster_size]
    imul rdi, rax
    add rdi, [model_grid]
    mov [r12 + LAYER.raster], rdi
    cmp dword [supports], 0
    jne .done
    mov rcx, rdi
    mov rdx, [raster_size]
    ZERO64
.clear:
    CLEAR64 rcx
    add rcx, 64
    sub rdx, 64
    jnz .clear
.done:
    ret

other_set:
    lea rax, [T + TC.setN0]
    lea rcx, [T + TC.setN1]
    cmp r12, rax
    mov r12, rax
    cmove r12, rcx
    ret

shrink:
    mov dword [r12 + SET.nc], 0
    mov dword [r12 + SET.ns], 16
    cmp dword [rbx + SET.nc], 0
    je .done
    mov dword [T + TC.track], 1
    mov dword [T + TC.lazy], 1
    PARAM eps, core_eps
    PARAM eps2, core_eps2
    PARAM min_area, core_area
    mov rsi, rbx
    lea rdi, [T + TC.setE]
    vmovsd xmm0, [T + TC.save + 128]
    vaddsd xmm0, xmm0, [T + TC.save + 136]
    vaddsd xmm1, xmm0, xmm0
    vmovsd [T + TC.md_max], xmm1
    push r12
    call offset
    call medial
    pop r12
    cmp dword [T + TC.setE + SET.nc], 0
    je .done
    mov dword [T + TC.track], 0
    mov dword [T + TC.lazy], 0
    PARAM eps, wall_eps
    PARAM eps2, wall_eps2
    PARAM min_area, wall_area
    lea rsi, [T + TC.setE]
    mov rdi, r12
    vmovsd xmm0, [T + TC.save + 136]
    vxorpd xmm0, xmm0, [sign_both]
    push r12
    call offset
    pop r12
.done:
    ret
