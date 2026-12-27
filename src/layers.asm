phase_contours:
    mov eax, 1
    lock xadd [next_contour], eax
    cmp eax, [nlayers]
    jae .done
    mov [T + TC.layer], eax
    call contour_layer
    jmp phase_contours
.done:
    ret

%macro PARAM 2
    mov rax, [%2]
    mov [T + TC.%1], rax
%endmacro

contour_layer:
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
    mov rdi, [T + TC.persist]
%macro PERSIST 2
    mov [r12 + LAYER.%1], rdi
    mov rsi, [rbx + SET.%1]
    mov ecx, [rbx + SET.%2]
    lea ecx, [rcx * 4 + 63]
    shr ecx, 6
    lea rcx, [rcx + 1]
%%copy:
%ifdef AVX2
    vmovdqu ymm0, [rsi]
    vmovdqu ymm1, [rsi + 32]
    vmovdqu [rdi], ymm0
    vmovdqu [rdi + 32], ymm1
%else
    vmovdqu32 zmm0, [rsi]
    vmovdqu32 [rdi], zmm0
%endif
    add rsi, 64
    add rdi, 64
    dec ecx
    jnz %%copy
%endmacro
    PERSIST x, ns
    PERSIST y, ns
    PERSIST cs, nc
    PERSIST cn, nc
    mov [T + TC.persist], rdi
    mov rsi, rbx
    push rbx
    push r12
    xor eax, eax
    call hatch
    call persist_hatch
    pop r12
    pop rbx
    mov [r12 + LAYER.h0], rax
    push r12
    mov rsi, rbx
    mov eax, 1
    call hatch
    call persist_hatch
    pop r12
    mov [r12 + LAYER.h1], rax
%assign orientation 2
%rep 2
    push r12
    mov rsi, r12
    mov eax, orientation
    call hatch
    call persist_hatch
    pop r12
    mov [r12 + LAYER.h0 + orientation * 8], rax
%assign orientation orientation + 1
%endrep
    cmp dword [pattern], 2
    jne .prepared
    mov dword [T + TC.pass], 2
%assign orientation 2
%rep 2
    push r12
    mov rsi, r12
    mov eax, orientation
    call hatch
    call persist_hatch
    pop r12
    mov [r12 + LAYER.wave2 + (orientation - 2) * 8], rax
%assign orientation orientation + 1
%endrep
    mov dword [T + TC.pass], 0
.prepared:
    mov rax, [T + TC.persist]
    sub rax, T
    mov rcx, THREAD_BYTES - 67108864
    cmp rax, rcx
    ja too_complex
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
    PARAM save + 136, margin_wall
    PARAM md_min, thin_least
    mov dword [T + TC.med_role], ROLE_OUTER
    lea r12, [T + TC.setN0]
    call shrink
    mov rsi, r12
    mov ecx, ROLE_OUTER
    push r12
    call add_loops
    pop r12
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
    call outer_layer
    call inner_walls
    cmp dword [shell_only], 0
    je .core
    call bridge_axis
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
    call bridge_axis
    mov rsi, [T + TC.core]
    call fill
.finish:
    call mark_overhangs
    call adhesion
    jmp support_paths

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
