%macro COPY_LOOP_POINTS 0
%ifdef AVX2
    vmovdqu ymm0, [r8 + rax * 4]
    vmovdqu ymm1, [r9 + rax * 4]
    vmovdqu ymm2, [r8 + rax * 4 + 32]
    vmovdqu ymm3, [r9 + rax * 4 + 32]
    vmovdqu [rdi], ymm0
    vmovdqu [rbp], ymm1
    vmovdqu [rdi + 32], ymm2
    vmovdqu [rbp + 32], ymm3
%else
    vmovdqu32 zmm0, [r8 + rax * 4]
    vmovdqu32 zmm1, [r9 + rax * 4]
    vmovdqu32 [rdi], zmm0
    vmovdqu32 [rbp], zmm1
%endif
    add rdi, 64
    add rbp, 64
    add eax, 16
%endmacro

add_loops:
    mov [T + TC.save], ecx
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    lea rax, [role_width]
    vcvtsd2ss xmm0, xmm0, [rax + rcx * 8]
    vmovss [T + TC.save + 4], xmm0
    xor ebx, ebx
.contour:
    cmp ebx, r12d
    jae .done
    mov r13d, [r10 + rbx * 4]
    mov r14d, [r11 + rbx * 4]
    add r14d, r13d
    inc ebx
    cmp dword [seam], 0
    jne .rear
    mov edi, r13d
    mov esi, 0x80000000
.aligned:
    mov eax, [r9 + rdi * 4]
    lea eax, [rax * 2]
    sub eax, [r8 + rdi * 4]
    cmp eax, esi
    cmovg ecx, edi
    cmovg esi, eax
    inc edi
    cmp edi, r14d
    jb .aligned
    jmp .copy
.rear:
%ifdef AVX2
%include "src-avx2/loops.inc"
%else
    vpbroadcastd zmm0, [int_min]
    mov ecx, r13d
.high:
    mov eax, r14d
    sub eax, ecx
    mov edx, 16
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFFFF
    bzhi edx, edx, eax
    kmovw k1, edx
    vpmaxsd zmm0{k1}, zmm0, [r9 + rcx * 4]
    add ecx, 16
    cmp ecx, r14d
    jb .high
    HMAXSD mm0, mm1
    vpbroadcastd zmm0, xmm0
    mov ecx, r13d
.find:
    vpcmpd k1, zmm0, [r9 + rcx * 4], EQ
    kmovw eax, k1
    test eax, eax
    jnz .found
    add ecx, 16
    jmp .find
%endif
.found:
    tzcnt eax, eax
    add ecx, eax
.copy:
    mov esi, [T + TC.npoint]
    lea rdi, [T + PV_X]
    lea rdi, [rdi + rsi * 4]
    lea rbp, [T + PV_Y]
    lea rbp, [rbp + rsi * 4]
    mov eax, ecx
.first:
    COPY_LOOP_POINTS
    cmp eax, r14d
    jb .first
    mov edx, r14d
    sub edx, eax
    movsxd rdx, edx
    lea rdi, [rdi + rdx * 4]
    lea rbp, [rbp + rdx * 4]
    mov eax, r13d
.second:
    COPY_LOOP_POINTS
    cmp eax, ecx
    jbe .second
    mov edx, r14d
    sub edx, r13d
    inc edx
    mov ecx, [T + TC.save]
    vmovss xmm0, [T + TC.save + 4]
    call add_path
    jmp .contour
.done:
    ret

coverage:
    xor edx, edx
    test rsi, rsi
    jz .done
    mov ecx, [T + TC.save + 24]
    sub ecx, [rsi]
    cmp ecx, [rsi + 4]
    jae .done
    mov edi, [rsi + 4]
    lea rdi, [rsi + rdi * 4 + 12]
    mov r8d, [rsi + rcx * 4 + 12]
    mov ecx, [rsi + rcx * 4 + 8]
.pair:
    cmp ecx, r8d
    jae .done
    mov r9d, [rdi + rcx * 4]
    mov r10d, [rdi + rcx * 4 + 4]
    add ecx, 2
    cmp r10d, eax
    jle .pair
    cmp r9d, r11d
    jge .done
    cmp r9d, eax
    jg .air
    cmp r10d, r11d
    cmovl r11d, r10d
    inc edx
    ret
.air:
    mov r11d, r9d
.done:
    ret

put_solid:
    cmp dword [T + TC.pass], 0
    jne .done
    mov ecx, [T + TC.owner]
    mov ecx, [T + RAW_X + rcx * 4]
    cmp ecx, [T + TC.dir]
    je .keep
    cmp dword [T + TC.scoring], 0
    je .done
.keep:
    push rdi
    push r8
    push r9
    push r10
    push rax
    mov eax, r8d
    mov r11d, [rsp]
    mov edi, ROLE_BOTTOM
    cmp dword [T + TC.layer], 0
    je .store
.next:
    mov r11d, [rsp]
    mov rsi, [T + TC.save + 48]
    call coverage
    test edx, edx
    jz .unsupported
    cmp r11d, [rsp]
    je .supported
    sub r11d, [T + TC.anchor]
    lea ecx, [rax + 20000]
    cmp r11d, ecx
    jg .supported
    mov r10d, [T + TC.anchor]
    lea r11d, [r11 + r10]
    jmp .start_bridge
.supported:
    cmp dword [T + TC.scoring], 0
    jne .advance
    mov rsi, [T + TC.save + 40]
    call coverage
    mov edi, ROLE_TOP
    test edx, edx
    jz .store
    mov edi, ROLE_SOLID
    cmp dword [T + TC.small], 0
    jne .store
    cmp qword [T + TC.near_top], 0
    je .store
    push r11
    mov rsi, [T + TC.near_top]
    call coverage
    test edx, edx
    jz .solid
    mov rsi, [T + TC.far_top]
    call coverage
    test edx, edx
    jnz .solid
    mov edi, ROLE_ROOF
    jmp .spread
.solid:
    mov edi, ROLE_SOLID
.spread:
    pop rsi
    mov ecx, r11d
    sub ecx, eax
    cmp ecx, [T + TC.anchor]
    ja .right
    cmp r11d, esi
    je .store
    cmp edi, ROLE_SOLID
    jne .right
    mov edi, ROLE_ROOF
.right:
    mov ecx, esi
    sub ecx, r11d
    cmp ecx, [T + TC.anchor]
    cmovle r11d, esi
    jmp .store
.start_bridge:
    push rax
    mov eax, r11d
    mov r11d, [rsp + 8]
    mov rsi, [T + TC.save + 48]
    call coverage
    pop rax
.unsupported:
    mov edi, ROLE_BRIDGE
    xor edx, edx
    cmp eax, [rsp + 24]
    setg dl
    cmp r11d, [rsp]
    jge .bridge
    add edx, 2
    add r11d, [T + TC.anchor]
    cmp r11d, [rsp]
    cmovg r11d, [rsp]
.bridge:
    mov ecx, r11d
    sub ecx, eax
    cmp ecx, 60000
    jae .store
    mov edi, ROLE_BOTTOM
.store:
    mov ecx, r11d
    sub ecx, eax
    cmp ecx, [solid_least]
    jl .advance
    mov ecx, [T + TC.nsolid]
    cmp ecx, SLOTS - 65536
    ja too_complex
    cmp edi, ROLE_ROOF
    jne .new
    cmp eax, [rsp + 24]
    je .new
    test ecx, ecx
    jz .new
    cmp eax, [T + SO_B + rcx * 4 - 4]
    jne .new
    cmp edi, [T + SO_KIND + rcx * 4 - 4]
    jne .new
    mov [T + SO_B + rcx * 4 - 4], r11d
    jmp .advance
.new:
    mov [T + SO_A + rcx * 4], eax
    mov [T + SO_B + rcx * 4], r11d
    mov [T + SO_KIND + rcx * 4], edi
    mov [T + SO_J + rcx * 4], ebp
    mov edi, [T + TC.owner]
    mov [T + SO_IA + rcx * 4], edi
    mov [T + SO_IB + rcx * 4], edx
    inc dword [T + TC.nsolid]
.advance:
    mov eax, r11d
    cmp eax, [rsp]
    jl .next
    add rsp, 8
    pop r10
    pop r9
    pop r8
    pop rdi
.done:
    ret

put_sparse:
    cmp dword [T + TC.scoring], 0
    jne .done
    cmp dword [T + TC.pass], 1
    je .straight
    cmp dword [opt_top], 0
    je .base
    cmp dword [T + TC.pass], 2
    je .clip
    cmp dword [sparse_rate], 1 << 28
    jae .base
    cmp dword [pattern], 1
    jne .regular
    test byte [T + TC.save + 24], 1
    jmp .schedule
.regular:
    test byte [T + TC.save + 24], 3
.schedule:
    setnz [T + TC.save + 29]
    jz .clip
    cmp byte [T + TC.save + 28], 0
    jne .done
    cmp dword [pattern], 2
    je .done
.clip:
    push rax
    push r8
    push r9
    push r10
    push r11
    push rdi
    push rdx
.piece:
    mov rsi, [T + TC.next_top]
    mov r11d, [rsp + 16]
    call coverage
    cmp dword [pattern], 2
    je .wave_piece
    test edx, edx
    jnz .normal_piece
    cmp byte [T + TC.save + 29], 0
    jne .next
    jmp .selected
.normal_piece:
    cmp byte [T + TC.save + 28], 0
    jne .next
    jmp .selected
.wave_piece:
    add edx, edx
    cmp edx, [T + TC.pass]
    jne .next
.selected:
    mov ecx, r11d
    sub ecx, eax
    cmp ecx, [solid_least]
    jl .next
    mov edx, -1
    mov r10d, edx
    cmp eax, [rsp + 48]
    cmove r10d, [rsp + 24]
    cmp r11d, [rsp + 16]
    cmove edx, [rsp]
    call .keep
.next:
    mov eax, r11d
    cmp eax, [rsp + 16]
    jl .piece
    pop rdx
    pop rdi
    pop r11
    pop r10
    pop r9
    pop r8
    pop rax
    ret
.base:
    cmp dword [pattern], 2
    jne .straight
    cmp dword [opt_top], 0
    jne .rate
    cmp dword [T + TC.pass], 2
    je .keep
    ret
.rate:
    cmp byte [T + TC.save + 28], 0
    je .clip
    ret
.straight:
    cmp byte [T + TC.save + 28], 0
    jne .done
.keep:
    mov ecx, [T + TC.nsparse]
    cmp ecx, SLOTS - 64
    ja too_complex
    lea rsi, [T + SP_A]
    mov [rsi + rcx * 4], eax
    lea rsi, [T + SP_B]
    mov [rsi + rcx * 4], r11d
    lea rsi, [T + SP_IA]
    mov [rsi + rcx * 4], r10d
    lea rsi, [T + SP_IB]
    mov [rsi + rcx * 4], edx
    lea rsi, [T + SP_J]
    mov [rsi + rcx * 4], ebp
    lea rsi, [T + SP_KIND]
    mov dword [rsi + rcx * 4], 0
    inc ecx
    mov [T + TC.nsparse], ecx
.done:
    ret

prepare_axes:
    mov r12d, [T + TC.layer]
    mov r13d, r12d
    add r13d, [opt_top]
    add r13d, 2
    cmp r13d, [nlayers]
    cmova r13d, [nlayers]
    mov eax, [opt_bottom]
    cmp eax, 1
    adc eax, 0
    sub r12d, eax
    jns .range
    xor r12d, r12d
.range:
    imul r12, LAYER_BYTES
    imul r13, LAYER_BYTES
    add r12, [layers]
    add r13, [layers]
    jmp .check
.busy:
    pause
.check:
    mov rax, [r12 + LAYER.h2]
    test rax, rax
    jg .next
    js .busy
    or rdx, -1
    lock cmpxchg [r12 + LAYER.h2], rdx
    jne .check
    push r13
    push r12
    mov rsi, r12
    mov eax, 3
    call hatch
    call persist_hatch
    mov rsi, [rsp]
    mov [rsi + LAYER.h3], rax
    mov eax, 2
    call hatch
    call persist_hatch
    pop r12
    pop r13
    mov [r12 + LAYER.h2], rax
    mov rax, [T + TC.persist]
    sub rax, T
    mov rcx, THREAD_BYTES - 67108864
    cmp rax, rcx
    ja too_complex
.next:
    add r12, LAYER_BYTES
    cmp r12, r13
    jb .check
    ret

fill:
    cmp dword [rsi + SET.nc], 0
    jne .some
    ret
.some:
    mov dword [T + TC.pass], 0
    call prepare_core
    cmp dword [T + TC.scoring], 0
    je .normal
    call prepare_axes
    mov dword [T + TC.solid_dir], 3
.score:
    mov eax, [T + TC.solid_dir]
    mov rsi, [T + TC.core]
    call .pass
    call score_bridges
    dec dword [T + TC.solid_dir]
    jns .score
    mov dword [T + TC.scoring], 0
    mov rsi, [T + TC.core]
    mov ecx, [rsi + SET.nc]
    xor eax, eax
.axes:
    dec ecx
    mov edx, [T + RAW_X + rcx * 4]
    bts eax, edx
    test ecx, ecx
    jnz .axes
    mov edx, [T + TC.direction]
    btr eax, edx
    mov [T + TC.axes], eax
.extra:
    bsf eax, [T + TC.axes]
    jz .normal
    btr [T + TC.axes], eax
    mov rsi, [T + TC.core]
    call .pass
    call link_solid
    jmp .extra
.normal:
    mov rsi, [T + TC.core]
    mov eax, [T + TC.direction]
    call .pass
    call link_solid
    cmp qword [arg_infill], 0
    je .done
    cmp dword [pattern], 0
    jne .pattern
    jmp link_sparse
.pattern:
    cmp dword [T + TC.save + 60], 0
    jne .done
    cmp dword [pattern], 2
    je .gyroid
    call link_sparse
    mov dword [T + TC.pass], 1
    mov rsi, [T + TC.core]
    mov eax, [T + TC.direction]
    xor eax, 1
    call .pass
    jmp link_sparse
.gyroid:
    call link_sparse
    call wave_plan
    mov dword [T + TC.pass], 2
    mov rsi, [T + TC.core]
    mov eax, [T + TC.wave_axis]
    call .pass
    mov dword [T + TC.pass], 0
    jmp gyroid
.done:
    ret
.pass:
    mov [T + TC.src], rsi
    call hatch
    mov dword [T + TC.nsolid], 0
    mov dword [T + TC.nsparse], 0
    mov eax, [T + TC.layer]
    mov rsi, [layers]
    mov ecx, [T + TC.dir]
    cmp dword [T + TC.pass], 2
    jne .index
    add ecx, 2
.index:
    imul edx, eax, LAYER_BYTES
    lea rsi, [rsi + rdx]
    lea rsi, [rsi + rcx * 8 + LAYER.h0]
    lea rdi, [T + SCRATCH]
    xor r8d, r8d
    xor r9d, r9d
    mov qword [T + TC.save + 40], 0
    mov qword [T + TC.save + 48], 0
    mov qword [T + TC.far_top], 0
    mov qword [T + TC.near_top], 0
    mov qword [T + TC.next_top], 0
    mov edx, 80000
    cmp dword [T + TC.dir], 2
    cmovb edx, [shell_anchor]
    mov [T + TC.anchor], edx
    mov ecx, 1
.above:
    lea edx, [rax + rcx]
    cmp edx, [nlayers]
    jae .above_out
    imul edx, ecx, LAYER_BYTES
    mov r10, [rsi + rdx]
    cmp ecx, 1
    jne .above_far
    mov [T + TC.save + 40], r10
.above_far:
    cmp eax, [opt_bottom]
    jbe .ordinary
    vmovsd xmm0, [arg_infill]
    vucomisd xmm0, [hundred]
    jae .ordinary
    mov edx, [opt_top]
    cmp ecx, edx
    jne .near
    mov [T + TC.far_top], r10
.near:
    dec edx
    cmp ecx, edx
    jne .ordinary
    mov [T + TC.near_top], r10
.ordinary:
    cmp ecx, [opt_top]
    jbe .roof
    mov [T + TC.next_top], r10
    jmp .above_done
.roof:
    mov [rdi + r8 * 8], r10
    inc r8d
    inc ecx
    jmp .above
.above_out:
    cmp ecx, [opt_top]
    ja .above_done
    inc r9d
.above_done:
    mov ecx, 1
.below:
    mov edx, eax
    sub edx, ecx
    js .below_out
    imul edx, ecx, LAYER_BYTES
    neg rdx
    mov r10, [rsi + rdx]
    cmp ecx, 1
    jne .below_far
    mov [T + TC.save + 48], r10
.below_far:
    cmp ecx, [opt_bottom]
    ja .below_done
    mov [rdi + r8 * 8], r10
    inc r8d
    inc ecx
    jmp .below
.below_out:
    cmp ecx, [opt_bottom]
    ja .below_done
    inc r9d
.below_done:
    vmovsd xmm0, [arg_infill]
    vucomisd xmm0, [hundred]
    jb .sparse
    inc r9d
.sparse:
    or r9d, [T + TC.scoring]
    mov [T + TC.save + 56], r8d
    mov [T + TC.save + 60], r9d
    xor ebp, ebp
.line:
    cmp ebp, [T + TC.nlines]
    jae .lines_done
    mov eax, [T + TC.nsolid]
    lea rsi, [T + LINE_SOLID]
    mov [rsi + rbp * 4], eax
    mov eax, [T + TC.nsparse]
    lea rsi, [T + LINE_SPARSE]
    mov [rsi + rbp * 4], eax
    mov eax, [T + TC.jbase]
    add eax, ebp
    mov [T + TC.save + 24], eax
    imul eax, [sparse_rate]
    and eax, (1 << 30) - 1
    cmp eax, [sparse_rate]
    setae [T + TC.save + 28]
    lea rsi, [T + LINE_FIRST]
    mov r12d, [rsi + rbp * 4]
    mov r13d, [rsi + rbp * 4 + 4]
    sub r13d, r12d
    shr r13d, 1
    jz .line_next
    lea rsi, [T + CROSS_SORT]
    lea r12, [rsi + r12 * 8]

    lea r8, [T + IV_A]
    lea r9, [T + IV_B]
    lea r10, [T + IW_A]
    lea r11, [T + IW_B]
    xor ecx, ecx
    xor ebx, ebx
    cmp dword [T + TC.save + 60], 0
    jne .inner_done
    mov ebx, r13d
.load:
    mov rax, rcx
    shl rax, 4
    mov edx, [r12 + rax + 4]
    mov [r8 + rcx * 4], edx
    mov edx, [r12 + rax + 12]
    mov [r9 + rcx * 4], edx
    inc ecx
    cmp ecx, ebx
    jb .load
    mov dword [T + TC.save + 64], 0
.neighbour:
    mov ecx, [T + TC.save + 64]
    cmp ecx, [T + TC.save + 56]
    jae .inner_done
    inc dword [T + TC.save + 64]
    mov rsi, [T + SCRATCH + rcx * 8]
    mov ecx, [T + TC.save + 24]
    sub ecx, [rsi]
    cmp ecx, [rsi + 4]
    jae .empty
    mov edi, [rsi + 4]
    lea rdi, [rsi + rdi * 4 + 12]
    mov eax, [rsi + rcx * 4 + 12]
    mov [T + TC.save + 68], eax
    mov r14d, [rsi + rcx * 4 + 8]
    xor ecx, ecx
    xor esi, esi
.cross:
    cmp ecx, ebx
    jae .crossed
    cmp r14d, [T + TC.save + 68]
    jae .crossed
    mov eax, [r8 + rcx * 4]
    mov edx, [rdi + r14 * 4]
    cmp eax, edx
    cmovl eax, edx
    mov [r10 + rsi * 4], eax
    mov edx, [r9 + rcx * 4]
    cmp edx, [rdi + r14 * 4 + 4]
    jl .own_ends
    mov edx, [rdi + r14 * 4 + 4]
    add r14d, 2
    jmp .ends
.own_ends:
    inc ecx
.ends:
    mov [r11 + rsi * 4], edx
    cmp edx, eax
    setg al
    movzx eax, al
    add esi, eax
    jmp .cross
.crossed:
    mov ebx, esi
    xchg r8, r10
    xchg r9, r11
    test ebx, ebx
    jnz .neighbour
.empty:
    xor ebx, ebx
.inner_done:
    mov [T + TC.save + 72], r8
    mov [T + TC.save + 80], r9
    mov [T + TC.save + 88], ebx
    xor r14d, r14d
    mov dword [T + TC.owner], 0
.interval:
    mov r8d, [r12 + 4]
    mov r9d, [r12]
    mov eax, [r12 + 12]
    mov [T + TC.save + 92], eax
    mov eax, [r12 + 8]
    mov [T + TC.save + 96], eax
    mov [T + TC.save + 100], r8d
    add r12, 16
    mov eax, [T + RAW_SRC + r9 * 4]
    mov ecx, [T + RAW_Y + rax * 4]
    test ecx, ecx
    jns .owner
    mov ecx, [T + TC.owner]
    mov [T + RAW_Y + rax * 4], ecx
.owner:
    mov [T + TC.owner], ecx
    movzx eax, byte [T + FLAG + rcx]
    mov [T + TC.small], eax
    test eax, eax
    jnz .interval_end
.sub:
    mov rdi, [T + TC.save + 72]
    mov rsi, [T + TC.save + 80]
    cmp r14d, [T + TC.save + 88]
    jae .interval_end
    mov eax, [rdi + r14 * 4]
    cmp eax, [T + TC.save + 100]
    jge .current
    inc r14d
    jmp .sub
.current:
    cmp eax, [T + TC.save + 92]
    jge .interval_end
    mov r11d, [rsi + r14 * 4]
    inc r14d
.merge:
    cmp r14d, [T + TC.save + 88]
    jae .last_inner
    mov ecx, [rdi + r14 * 4]
    cmp ecx, [T + TC.save + 92]
    jge .last_inner
    sub ecx, r11d
    cmp ecx, [shell_least]
    jge .not_last
    mov r11d, [rsi + r14 * 4]
    inc r14d
    jmp .merge
.last_inner:
    mov ecx, [T + TC.save + 92]
    sub ecx, r11d
    cmp ecx, [shell_least]
    jge .not_last
    mov r11d, [T + TC.save + 92]
    mov edx, [T + TC.save + 96]
    jmp .left
.not_last:
    sub r11d, [shell_anchor]
    mov edx, -1
.left:
    mov r10d, -1
    cmp r8d, [T + TC.save + 100]
    jne .anchor_left
    mov ecx, eax
    sub ecx, r8d
    cmp ecx, [shell_least]
    jge .anchor_left
    mov eax, r8d
    mov r10d, r9d
    jmp .sized
.anchor_left:
    add eax, [shell_anchor]
.sized:
    mov ecx, r11d
    sub ecx, eax
    cmp ecx, [solid_least]
    jl .sub
    push r11
    push rdx
    call put_sparse
    cmp eax, r8d
    jle .no_solid
    mov edx, -1
    call put_solid
.no_solid:
    pop r9
    pop r8
    jmp .sub
.interval_end:
    mov eax, [T + TC.save + 92]
    cmp eax, r8d
    jle .interval_next
    mov edx, [T + TC.save + 96]
    call put_solid
.interval_next:
    dec r13d
    jnz .interval
.line_next:
    inc ebp
    jmp .line
.lines_done:
    mov eax, [T + TC.nsolid]
    lea rsi, [T + LINE_SOLID]
    mov [rsi + rbp * 4], eax
    mov eax, [T + TC.nsparse]
    lea rsi, [T + LINE_SPARSE]
    mov [rsi + rbp * 4], eax
    ret

put_point:
    mov eax, [T + TC.jbase]
    add eax, ecx
    cmp dword [T + TC.dir], 2
    jb .diagonal
    imul eax, [axis_step]
    mov ecx, edx
    cmp dword [T + TC.dir], 3
    je .xy
    xchg ecx, eax
    jmp .xy
.diagonal:
    imul eax, [line_step]
    cmp dword [T + TC.dir], 0
    jne .turned
    lea ecx, [rdx + rax - BIAS]
    sub edx, eax
    lea eax, [rdx + BIAS]
    jmp .store
.turned:
    lea ecx, [rax + rdx - BIAS]
    sub eax, edx
    add eax, BIAS
.store:
    sar eax, 1
    sar ecx, 1
.xy:
    mov edx, [T + TC.save + 4]
    lea rsi, [T + PV_X]
    mov [rsi + rdx * 4], eax
    lea rsi, [T + PV_Y]
    mov [rsi + rdx * 4], ecx
    inc edx
    mov [T + TC.save + 4], edx
    ret

%macro LINKER 4
%1:
    xor ebx, ebx
.start:
    cmp ebx, [T + TC.%3]
    jae .done
    lea rsi, [T + %2_KIND]
    cmp dword [rsi + rbx * 4], 0
    jl .start_next
    mov eax, [T + TC.npoint]
    mov [T + TC.save + 4], eax
    mov eax, [rsi + rbx * 4]
    mov [T + TC.kind], eax
    mov ebp, ebx
    xor r14d, r14d
.walk:
    lea rsi, [T + %2_KIND]
    mov ecx, [rsi + rbp * 4]
    mov dword [rsi + rbp * 4], -1
    lea rsi, [T + %2_A]
    lea rdi, [T + %2_B]
    mov r12d, [rsi + rbp * 4]
    mov r13d, [rdi + rbp * 4]
    test r14d, r14d
    jz .forward
    xchg r12d, r13d
.forward:
    lea rsi, [T + %2_J]
    mov ecx, [rsi + rbp * 4]
    push rcx
    mov edx, r12d
    call put_point
    mov ecx, [rsp]
    mov edx, r13d
    call put_point
    pop rcx
%ifidn %2, SP
    mov eax, [T + SP_J + rbp * 4]
    lea rsi, [T + LINE_SPARSE]
    mov edx, [rsi + rax * 4 + 4]
    cmp edx, [T + TC.nsparse]
    jae .finish
    mov ecx, [T + SP_J + rdx * 4]
    mov edx, ecx
    sub edx, eax
    mov eax, [sparse_rate]
    imul rdx, rax
    shr rdx, 1
    cmp rdx, 1 << 30
    jae .finish
%else
    inc ecx
%endif
    cmp ecx, [T + TC.nlines]
    jae .finish
    lea rsi, [T + %4]
    mov edx, [rsi + rcx * 4]
    mov r8d, [rsi + rcx * 4 + 4]
    lea rsi, [T + %2_A]
    lea rdi, [T + %2_B]
    xor r14d, 1
    cmovz rdi, rsi
    lea rsi, [T + %2_KIND]
    mov r9d, 0x7FFFFFFF
    mov r10d, -1
.candidate:
    cmp edx, r8d
    jae .picked
    mov eax, [T + TC.kind]
    cmp dword [rsi + rdx * 4], eax
    jne .candidate_next
    mov eax, [rdi + rdx * 4]
    sub eax, r13d
    mov ecx, eax
    neg ecx
    cmovs ecx, eax
    cmp ecx, r9d
    cmovl r9d, ecx
    cmovl r10d, edx
.candidate_next:
    inc edx
    jmp .candidate
.picked:
    test r10d, r10d
    js .finish
%ifidn %2, SO
    cmp r9d, [solid_reach]
    jg .finish
%else
    cmp dword [pattern], 1
    je .finish
    cmp dword [T + TC.dir], 2
    jae .finish
    cmp r9d, [sparse_reach]
    jg .finish
    lea rsi, [T + SP_IB]
    lea rdi, [T + SP_IA]
    test r14d, r14d
    cmovz rsi, rdi
    mov eax, [rsi + rbp * 4]
    mov ecx, [rsi + r10 * 4]
    call follow_edge
    test eax, eax
    jz .finish
%endif
    mov ebp, r10d
    jmp .walk
.finish:
    mov esi, [T + TC.npoint]
    mov edx, [T + TC.save + 4]
    sub edx, esi
%ifidn %2, SO
    mov ecx, [T + TC.kind]
%else
    mov ecx, ROLE_SPARSE
%endif
    lea rax, [role_width]
    vmovsd xmm0, [rax + rcx * 8]
%ifidn %2, SO
    cmp dword [T + TC.layer], 0
    jne .width
    vsubsd xmm0, xmm0, [first_spacing]
.width:
%endif
    vcvtsd2ss xmm0, xmm0, xmm0
    call add_path
.start_next:
    inc ebx
    jmp .start
.done:
    ret
%endmacro

LINKER link_solid, SO, nsolid, LINE_SOLID
LINKER link_sparse, SP, nsparse, LINE_SPARSE

follow_edge:
    cmp eax, ecx
    jne .apart
    test eax, eax
    js .fail
    mov eax, 1
    ret
.apart:
    test eax, eax
    js .fail
    test ecx, ecx
    js .fail
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r10
    mov r12d, eax
    mov r13d, ecx
    lea rsi, [T + SP_J]
    mov eax, [rsi + rbp * 4]
    add eax, [T + TC.jbase]
    imul eax, [line_step]
    vcvtsi2sd xmm6, FP_SRC, eax
    mov eax, [rsi + r10 * 4]
    sub eax, [rsi + rbp * 4]
    imul eax, [line_step]
    vcvtsi2sd xmm7, FP_SRC, eax
    vaddsd xmm7, xmm7, xmm6
    vsubsd xmm6, xmm6, [band_slack]
    vaddsd xmm7, xmm7, [band_slack]
    vmovsd [T + TC.band_lo], xmm6
    vmovsd [T + TC.band_hi], xmm7
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    xor ebx, ebx
    mov ebp, [rsi + SET.nc]
.search:
    lea edx, [rbp - 1]
    cmp ebx, edx
    jae .owner
    lea edx, [rbx + rbp]
    shr edx, 1
    cmp [r10 + rdx * 4], r12d
    cmova ebp, edx
    cmovbe ebx, edx
    jmp .search
.owner:
    mov r14d, [r10 + rbx * 4]
    mov r11d, [r11 + rbx * 4]
    add r11d, r14d
    cmp r13d, r14d
    jb .fail_pop
    cmp r13d, r11d
    jae .fail_pop

    mov edx, [T + TC.save + 4]
    lea rsi, [T + PV_X]
    lea rdi, [T + PV_Y]
    dec edx
    LOADPT xmm5, rsi, rdi, rdx
    vmovapd xmm0, xmm5
    vxorpd xmm3, xmm3, xmm3
    vxorpd xmm9, xmm9, xmm9
    mov eax, r12d
    xor ecx, ecx
.ahead:
    inc eax
    cmp eax, r11d
    cmove eax, r14d
    LOADPT xmm1, r8, r9, rax
    vsubpd xmm2, xmm1, xmm0
    call .slope
    vaddsd xmm3, xmm3, xmm2
    vmovapd xmm0, xmm1
    inc ecx
    vucomisd xmm3, [follow_limit]
    ja .ahead_far
    cmp eax, r13d
    jne .ahead
    jmp .ahead_done
.ahead_far:
    vmovsd xmm3, [plus_inf_d]
.ahead_done:
    mov ebx, ecx
    vmovapd xmm0, xmm5
    vxorpd xmm4, xmm4, xmm4
    vxorpd xmm9, xmm9, xmm9
    mov eax, r12d
    xor ecx, ecx
    lea ebp, [r13 + 1]
    cmp ebp, r11d
    cmove ebp, r14d
.back:
    LOADPT xmm1, r8, r9, rax
    vsubpd xmm2, xmm1, xmm0
    call .slope
    vaddsd xmm4, xmm4, xmm2
    vmovapd xmm0, xmm1
    inc ecx
    vucomisd xmm4, [follow_limit]
    ja .back_far
    cmp eax, ebp
    je .back_done
    cmp eax, r14d
    cmove eax, r11d
    dec eax
    jmp .back
.back_far:
    vmovsd xmm4, [plus_inf_d]
.back_done:
    vminsd xmm2, xmm3, xmm4
    vucomisd xmm2, [follow_limit]
    ja .fail_pop
    mov edx, [T + TC.save + 4]
    vucomisd xmm3, xmm4
    ja .emit_back
    mov eax, r12d
.emit_ahead:
    inc eax
    cmp eax, r11d
    cmove eax, r14d
    mov ecx, [r8 + rax * 4]
    mov [rsi + rdx * 4], ecx
    mov ecx, [r9 + rax * 4]
    mov [rdi + rdx * 4], ecx
    inc edx
    cmp eax, r13d
    jne .emit_ahead
    jmp .emitted
.emit_back:
    mov eax, r12d
.emit_back_next:
    mov ecx, [r8 + rax * 4]
    mov [rsi + rdx * 4], ecx
    mov ecx, [r9 + rax * 4]
    mov [rdi + rdx * 4], ecx
    inc edx
    cmp eax, ebp
    je .emitted
    cmp eax, r14d
    cmove eax, r11d
    dec eax
    jmp .emit_back_next
.emitted:
    mov [T + TC.save + 4], edx
    mov eax, 1
    jmp .out
.fail_pop:
    xor eax, eax
.out:
    pop r10
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
.fail:
    xor eax, eax
    ret
.slope:
    vshufpd xmm6, xmm1, xmm1, 1
    vaddsd xmm7, xmm6, xmm1
    cmp dword [T + TC.dir], 0
    jne .band
    vsubsd xmm7, xmm6, xmm1
    vaddsd xmm7, xmm7, [bias_d]
.band:
    vucomisd xmm7, [T + TC.band_lo]
    jb .stray
    vucomisd xmm7, [T + TC.band_hi]
    ja .stray
    vshufpd xmm6, xmm2, xmm2, 1
    vaddsd xmm7, xmm2, xmm6
    vsubsd xmm8, xmm6, xmm2
    vandpd xmm7, xmm7, [abs_mask]
    vandpd xmm8, xmm8, [abs_mask]
    cmp dword [T + TC.dir], 0
    je .sloped
    vmovapd xmm6, xmm7
    vmovapd xmm7, xmm8
    vmovapd xmm8, xmm6
.sloped:
    vmulpd xmm2, xmm2, xmm2
    vhaddpd xmm2, xmm2, xmm2
    vsqrtsd xmm2, xmm2, xmm2
    vmulsd xmm7, xmm7, [flat_ratio]
    vucomisd xmm8, xmm7
    jae .steep
    vaddsd xmm9, xmm9, xmm2
    vucomisd xmm9, [flat_limit]
    jbe .steep
    vaddsd xmm2, xmm2, [follow_limit]
.steep:
    ret
.stray:
    vmovsd xmm2, [plus_inf_d]
    ret
