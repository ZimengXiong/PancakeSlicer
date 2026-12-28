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
    cmp ecx, [r10]
    cmovb ecx, [r10]
.pair:
    cmp ecx, r8d
    jae .end
    cmp [rdi + rcx * 4 + 4], eax
    jg .match
    add ecx, 2
    jmp .pair
.end:
    mov [r10], ecx
    ret
.match:
    mov [r10], ecx
    mov r9d, [rdi + rcx * 4]
    mov r10d, [rdi + rcx * 4 + 4]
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
    lea r10, [T + TC.save + 120]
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
    lea r10, [T + TC.save + 124]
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
    lea r10, [T + TC.save + 128]
    call coverage
    test edx, edx
    jz .solid
    mov rsi, [T + TC.far_top]
    lea r10, [T + TC.save + 132]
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
    lea r10, [T + TC.save + 120]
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
    sub r10d, r11d
    shr r10d, 1
    cmp r10d, [T + TC.anchor]
    cmova r10d, [T + TC.anchor]
    add r11d, r10d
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
    cmp dword [T + TC.scoring], 0
    jne .new
    cmp eax, [rsp + 24]
    je .new
    test ecx, ecx
    jz .new
    cmp eax, [T + SO_B + rcx * 4 - 4]
    jne .new
    mov esi, [T + SO_KIND + rcx * 4 - 4]
    cmp edi, esi
    je .combine
    cmp edi, ROLE_BRIDGE
    jae .new
    cmp esi, ROLE_BRIDGE
    jae .new
    cmp edi, ROLE_SOLID
    je .right_solid
    cmp esi, ROLE_SOLID
    jne .new
    mov esi, eax
    sub esi, [T + SO_A + rcx * 4 - 4]
    mov edx, [T + TC.anchor]
    add edx, edx
    cmp esi, edx
    ja .new
    mov [T + SO_KIND + rcx * 4 - 4], edi
    jmp .combine
.right_solid:
    mov esi, r11d
    sub esi, eax
    mov edx, [T + TC.anchor]
    add edx, edx
    cmp esi, edx
    ja .new
.combine:
    mov [T + SO_B + rcx * 4 - 4], r11d
    cmp r11d, [T + TC.save + 92]
    jne .advance
    and dword [T + SO_IB + rcx * 4 - 4], 1
    jmp .advance
.new:
    mov [T + SO_A + rcx * 4], eax
    mov [T + SO_B + rcx * 4], r11d
    mov [T + SO_KIND + rcx * 4], edi
    mov [T + SO_J + rcx * 4], ebp
    mov edi, [T + TC.owner]
    mov [T + SO_IA + rcx * 4], edi
    cmp dword [T + TC.scoring], 0
    jne .held
    xor edx, edx
    cmp eax, [T + TC.save + 100]
    setne dl
    cmp r11d, [T + TC.save + 92]
    je .held
    or edx, 2
.held:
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
    cmp dword [T + TC.grounded], 0
    jne .transition
    cmp dword [supports], 0
    jne .transition
    cmp dword [sparse_rate], 1 << 28
    jae .base
    cmp dword [pattern], 1
    jne .rect
    test byte [T + TC.save + 24], 1
    jmp .schedule
.rect:
    test byte [T + TC.save + 24], 3
.schedule:
    setnz [T + TC.save + 29]
    jz .clip
    jmp .skip
.transition:
    cmp dword [sparse_rate], 1 << 29
    jae .base
    test byte [T + TC.save + 24], 1
    setz [T + TC.save + 29]
    jnz .clip
.skip:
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
    lea r10, [T + TC.save + 136]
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
    mov [T + SP_J + rcx * 4], ebp
    cmp dword [T + TC.pass], 2
    je .stored
    mov [T + SP_IA + rcx * 4], r10d
    mov [T + SP_IB + rcx * 4], edx
    mov dword [T + SP_KIND + rcx * 4], 0
.stored:
    inc ecx
    mov [T + TC.nsparse], ecx
.done:
    ret

%define NEARBY (SCRATCH + 1664)
%ifndef AVX2
%macro COUNT_BELOW 1
    vpaddd zmm6, zmm5, [int_%1]{1to16}
    vpaddd zmm6, zmm6, zmm21
    vpermi2d zmm6, zmm0, zmm1
    vpcmpd k3, zmm6, zmm16, LE
    vpaddd zmm5{k3}, zmm5, [int_%1]{1to16}
%endmacro
meet_neighbours:
    vmovdqu64 zmm0, [r12]
    vmovdqu64 zmm1, [r12 + 64]
    vmovdqu64 zmm2, [r12 + 128]
    vmovdqu64 zmm3, [r12 + 192]
    vpermt2d zmm0, zmm19, zmm1
    vpermt2d zmm2, zmm19, zmm3
    vshufi64x2 zmm16, zmm0, zmm2, 0x44
    vshufi64x2 zmm17, zmm0, zmm2, 0xEE
    mov eax, 0xFFFF
    bzhi eax, eax, ebx
    kmovw k7, eax
    vpcmpd k1, zmm16, zmm17, LT
    vmovdqa32 zmm18{k1}{z}, zmm22
    lea r9, [T + NEARBY]
    mov ecx, [T + TC.save + 56]
    shl ecx, 5
    lea r11, [r9 + rcx]
    cmp r9, r11
    jae .met
.next:
    mov eax, ebp
    sub eax, [r9 + 16]
    cmp eax, [r9 + 20]
    jae .empty
    mov rsi, [r9]
    mov r14d, [rsi + rbp * 4]
    mov ecx, [rsi + rbp * 4 + 4]
    sub ecx, r14d
    jz .empty
    test ecx, 1
    jnz .apart
    cmp ecx, 30
    ja .apart
    mov edi, -1
    bzhi edi, edi, ecx
    kmovd k1, edi
    kshiftrd k2, k1, 16
    mov rsi, [r9 + 8]
    lea rsi, [rsi + r14 * 4]
    cmp dword [rsi + rcx * 4 - 4], 0
    jl .apart
    vmovdqa32 zmm0, zmm20
    vmovdqa32 zmm1, zmm20
    vmovdqu32 zmm0{k1}, [rsi]
    vmovdqu32 zmm1{k2}, [rsi + 64]
    vpaddd zmm2, zmm18, zmm21
    vmovdqa32 zmm3, zmm18
    vpermi2d zmm2, zmm0, zmm1
    vpermi2d zmm3, zmm0, zmm1
    vpcmpd k3{k7}, zmm2, zmm16, GT
    vpcmpd k4{k7}, zmm17, zmm3, GT
    kortestw k3, k4
    jnz .search
.kept:
    add r9, 32
    cmp r9, r11
    jb .next
.met:
    vmovdqa32 zmm3, zmm16
    vpermt2d zmm3, zmm25, zmm17
    vpermt2d zmm16, zmm26, zmm17
    vmovdqu32 [r8], zmm3
    vmovdqu32 [r8 + 64], zmm16
    clc
    ret
.empty:
    xor ebx, ebx
    clc
    ret
.search:
    vpxor xmm5, xmm5, xmm5
    COUNT_BELOW sixteen
    COUNT_BELOW eight
    COUNT_BELOW four
    COUNT_BELOW two
    COUNT_BELOW one
    vmovdqa32 zmm2, zmm5
    vpermi2d zmm2, zmm0, zmm1
    vptestmd k1{k7}, zmm5, zmm23
    vpcmpd k1{k1}, zmm17, zmm2, LE
    vpcmpd k1{k1}, zmm16, zmm17, LT
    kxorw k1, k1, k7
    kortestw k1, k1
    jnz .cut
    vmovdqa32 zmm18, zmm5
    jmp .kept
.cut:
    vpsubd zmm3, zmm5, zmm21
    vpsubd zmm4, zmm3, zmm21
    vpermi2d zmm3, zmm0, zmm1
    vpermi2d zmm4, zmm0, zmm1
    vptestmd k1, zmm5, zmm23
    vpcmpd k2{k7}, zmm17, zmm3, GT
    vpcmpd k3{k2}, zmm17, zmm4, GT
    korw k3, k3, k1
    kandw k3, k3, k2
    vpcmpd k3{k3}, zmm16, zmm17, LT
    kortestw k3, k3
    jnz .apart
    vpcmpd k4{k7}, zmm16, zmm17, LT
    vmovdqa32 zmm3{k1}, zmm2
    vpminsd zmm17, zmm17, zmm3
    knotw k1, k1
    vmovdqa32 zmm16{k1}, zmm2
    vpcmpd k4{k4}, zmm16, zmm17, LT
    vpord zmm18, zmm5, zmm23
    kxorw k3, k4, k7
    kortestw k3, k3
    jz .kept
    vpcompressd zmm16{k4}{z}, zmm16
    vpcompressd zmm17{k4}{z}, zmm17
    vpcompressd zmm18{k4}{z}, zmm18
    kmovw ebx, k4
    popcnt ebx, ebx
    jz .empty
    mov eax, 0xFFFF
    bzhi eax, eax, ebx
    kmovw k7, eax
    jmp .kept
.apart:
    lea rax, [T + NEARBY]
    sub r9, rax
    shr r9d, 5
    mov [T + TC.save + 64], r9d
    call .met
    stc
    ret
%endif

prepare_below:
    mov r12d, [T + TC.layer]
    mov r13d, r12d
    dec r12d
    jmp prepare_axes.range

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
    mov dword [T + TC.loose], 1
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
    mov rax, r12
    call hold_block
    push r13
    push r12
    mov rsi, r12
    mov eax, 3
    call hatch_keep
    mov rsi, [rsp]
    mov [rsi + LAYER.h3], rax
    mov eax, 2
    call hatch_keep
    pop r12
    pop r13
    mov [r12 + LAYER.h2], rax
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
    call prepare_below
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
    test eax, 12
    jz .extra
    call prepare_axes
.extra:
    bsf eax, [T + TC.axes]
    jz .normal
    btr [T + TC.axes], eax
    mov rsi, [T + TC.core]
    call .pass
    call fit_bridge_rows
    call link_solid
    jmp .extra
.normal:
    mov rsi, [T + TC.core]
    mov eax, [T + TC.direction]
    call .pass
    mov rax, [T + TC.npoint]
    mov [T + TC.save + 176], rax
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
    mov ecx, [T + TC.nsparse]
    cmp dword [T + TC.nsolid], 0
    sete al
    movzx eax, al
    or ecx, eax
    mov [T + TC.save + 184], ecx
    call link_sparse
    call wave_plan
    mov dword [T + TC.pass], 2
    mov rsi, [T + TC.core]
    mov eax, [T + TC.wave_axis]
    call .pass
    mov dword [T + TC.pass], 0
    cmp dword [T + TC.save + 184], 0
    jne gyroid
    cmp dword [T + TC.grounded], 0
    je gyroid
    cmp dword [T + TC.nsparse], 0
    je .done
    mov eax, [T + TC.npath]
    push rax
    call gyroid
    pop rax
    cmp eax, [T + TC.npath]
    jne .done
    mov rax, [T + TC.save + 176]
    mov [T + TC.npoint], rax
    mov dword [T + TC.pass], 3
    mov rsi, [T + TC.core]
    mov eax, [T + TC.direction]
    call .pass
    jmp link_solid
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
    mov ecx, r8d
    shr ecx, 1
    jz .above_rev_done
    xor edx, edx
    lea r10d, [r8 - 1]
.above_rev:
    mov r11, [rdi + rdx * 8]
    mov rbp, [rdi + r10 * 8]
    mov [rdi + r10 * 8], r11
    mov [rdi + rdx * 8], rbp
    inc edx
    dec r10d
    dec ecx
    jnz .above_rev
.above_rev_done:
    mov r11d, r8d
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
    mov ecx, r8d
    sub ecx, r11d
    shr ecx, 1
    jz .below_rev_done
    mov edx, r11d
    lea r10d, [r8 - 1]
.below_rev:
    mov r11, [rdi + rdx * 8]
    mov rbp, [rdi + r10 * 8]
    mov [rdi + r10 * 8], r11
    mov [rdi + rdx * 8], rbp
    inc edx
    dec r10d
    dec ecx
    jnz .below_rev
.below_rev_done:
    vmovsd xmm0, [arg_infill]
    vucomisd xmm0, [hundred]
    jb .sparse
    inc r9d
.sparse:
    or r9d, [T + TC.scoring]
    cmp dword [T + TC.pass], 3
    jne .classified
    mov dword [T + TC.pass], 0
    mov r9d, 1
.classified:
    mov edx, [shell_anchor]
    mov [T + TC.save + 104], edx
    mov dword [T + TC.save + 68], 0
    test r9d, r9d
    jnz .footprint_done
    cmp dword [opt_top], 0
    je .footprint_done
    mov edx, [opt_walls]
    cmp dword [T + TC.pass], 2
    jne .footprint_store
    mov eax, [T + TC.anchor]
    add eax, 10000
    mov [T + TC.save + 104], eax
    mov eax, edx
    imul eax, [axis_step]
    add eax, 5000
    xor edx, edx
    mov ecx, 10000
    div ecx
    mov edx, eax
.footprint_store:
    mov [T + TC.save + 68], edx
.footprint_done:
    mov [T + TC.save + 56], r8d
    mov [T + TC.save + 60], r9d
    xor eax, eax
    xor edx, edx
    cmp dword [pattern], 2
    sete al
    mov ecx, 3
    mov esi, 1
    cmp dword [pattern], 1
    cmove ecx, esi
    cmp dword [T + TC.pass], 1
    je .unscheduled
    cmp dword [opt_top], 0
    je .unscheduled
    cmp dword [T + TC.grounded], 0
    jne .backed_idle
    cmp dword [supports], 0
    je .air_idle
.backed_idle:
    mov ecx, 1
    cmp dword [sparse_rate], 1 << 29
    jae .free_idle
    dec edx
    jmp .scheduled
.air_idle:
    cmp dword [sparse_rate], 1 << 28
    jb .scheduled
.free_idle:
    xor eax, eax
.unscheduled:
    mov edx, 4
.scheduled:
    mov [T + TC.idle_all], eax
    mov [T + TC.idle_step], ecx
    mov [T + TC.idle_free], edx
    xor eax, eax
    cmp dword [T + TC.pass], 2
    setne al
    mov [T + TC.idle_on], eax
%ifdef AVX2
    vpcmpeqd ymm6, ymm6, ymm6
%else
    test r9d, r9d
    jnz .listed
    lea rdx, [T + NEARBY]
    xor ecx, ecx
    jmp .list
.nearby:
    mov rsi, [rdi + rcx * 8]
    mov eax, [T + TC.jbase]
    sub eax, [rsi]
    movsxd r10, eax
    lea r10, [rsi + r10 * 4 + 8]
    mov [rdx], r10
    neg eax
    mov [rdx + 16], eax
    mov eax, [rsi + 4]
    mov [rdx + 20], eax
    lea rax, [rsi + rax * 4 + 12]
    mov [rdx + 8], rax
    add rdx, 32
    inc ecx
.list:
    cmp ecx, r8d
    jb .nearby
    vmovdqu32 zmm19, [split_bounds]
    vpbroadcastd zmm20, [int_max]
    vpternlogd zmm21, zmm21, zmm21, 0xFF
    vmovdqu32 zmm22, [odd_ranks]
    vpbroadcastd zmm23, [int_one]
    vmovdqu32 zmm25, [join_low]
    vpaddd zmm26, zmm25, [int_eight]{1to16}
.listed:
    mov eax, 0x5555
    kmovw k6, eax
    knotw k7, k6
%endif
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
    setae al
    mov [T + TC.save + 28], al
    movzx eax, al
    or eax, [T + TC.idle_all]
    mov ecx, [T + TC.save + 24]
    and ecx, [T + TC.idle_step]
    add ecx, [T + TC.idle_free]
    neg ecx
    sbb ecx, ecx
    and eax, ecx
    and eax, [T + TC.idle_on]
    mov [T + TC.idle], eax
    lea rsi, [T + LINE_FIRST]
    mov r12d, [rsi + rbp * 4]
    mov r13d, [rsi + rbp * 4 + 4]
    sub r13d, r12d
    shr r13d, 1
    jz .line_next
    lea rsi, [T + CROSS_SORT]
    lea r12, [rsi + r12 * 8]

    lea r8, [T + IV_A]
    lea r10, [T + IW_A]
    xor ecx, ecx
    xor ebx, ebx
    cmp dword [T + TC.save + 60], 0
    jne .bare
    cmp dword [T + TC.pass], 1
    jne .load_inner
    cmp byte [T + TC.save + 28], 0
    jne .inner_done
.load_inner:
%ifndef AVX2
    cmp r13d, 16
    ja .crowded
    mov eax, r13d
    shl eax, 4
    cmp dword [r12 + rax - 4], 0
    jl .crowded
    mov ebx, r13d
    push r12
    push r10
    call meet_neighbours
    pop r10
    jc .partial
    test ebx, ebx
    jz .inner_pop
    mov eax, [T + TC.save + 56]
    mov [T + TC.save + 64], eax
.partial:
    mov dword [T + TC.ranked], 0
    knotw k7, k6
    jmp .neighbour
.crowded:
    knotw k7, k6
%endif
    mov ebx, r13d
.load:
%ifdef AVX2
    vmovdqu ymm0, [r12 + rcx * 8]
    vmovdqu ymm1, [r12 + rcx * 8 + 32]
    vshufps ymm0, ymm0, ymm1, 0xDD
    vpermq ymm0, ymm0, 0xD8
    vmovdqu [r8 + rcx * 4], ymm0
%else
    vmovdqu64 zmm0, [r12 + rcx * 8]
    vpsrlq zmm0, zmm0, 32
    vpmovqd ymm0, zmm0
    vmovdqu [r8 + rcx * 4], ymm0
%endif
    add ecx, 8
    lea edx, [rbx * 2]
    cmp ecx, edx
    jb .load
    mov dword [T + TC.save + 64], 0
    mov dword [T + TC.ranked], 0
    push r12
.neighbour:
    mov ecx, [T + TC.save + 64]
    cmp ecx, [T + TC.save + 56]
    jae .flanks
    inc dword [T + TC.save + 64]
    mov rsi, [T + SCRATCH + rcx * 8]
    mov ecx, [T + TC.save + 24]
.project:
    sub ecx, [rsi]
    cmp ecx, [rsi + 4]
    jae .empty_pop
    mov edi, [rsi + 4]
    lea rdi, [rsi + rdi * 4 + 12]
    mov r12d, [rsi + rcx * 4 + 12]
    mov r14d, [rsi + rcx * 4 + 8]
    mov eax, r12d
    sub eax, r14d
    jbe .uneven
    test eax, 1
    jnz .uneven
    lea r11, [rdi + r14 * 4]
    lea edx, [rbx * 2]
    cmp eax, edx
    jne .no_fast
    cmp eax, 2
    jne .multiple
    mov esi, [r8]
    mov edx, [r8 + 4]
    cmp esi, edx
    jge .no_fast
    sub esi, [r11]
    mov r9d, [r11 + 4]
    sub r9d, edx
    or esi, r9d
    jns .neighbour
    jmp .no_fast
.multiple:
    xor ecx, ecx
%ifdef AVX2
.fast_chk:
    vmovdqu ymm0, [r8 + rcx * 4]
    vmovdqu ymm1, [r11 + rcx * 4]
    vpblendd ymm2, ymm0, ymm1, 0xAA
    vpblendd ymm3, ymm1, ymm0, 0xAA
    vpsubd ymm2, ymm2, ymm3
    vpsrlq ymm4, ymm0, 32
    vpcmpgtd ymm4, ymm4, ymm0
    vpandn ymm4, ymm4, ymm6
    vpsllq ymm4, ymm4, 32
    vpor ymm2, ymm2, ymm4
    vmovmskps esi, ymm2
    mov r9d, edx
    sub r9d, ecx
    cmp r9d, 8
    jae .fast_full
    bzhi esi, esi, r9d
.fast_full:
    test esi, esi
    jnz .no_fast
    add ecx, 8
    cmp ecx, edx
    jb .fast_chk
    jmp .neighbour
%else
.fast_chk:
    vmovdqu32 zmm0, [r8 + rcx * 4]
    vmovdqu32 zmm1, [r11 + rcx * 4]
    vpsrlq zmm2, zmm0, 32
    vpcmpd k1{k6}, zmm0, zmm2, GE
    vpcmpd k2{k6}, zmm1, zmm0, GT
    vpcmpd k3{k7}, zmm1, zmm0, LT
    korw k2, k2, k3
    korw k2, k2, k1
    mov r9d, edx
    sub r9d, ecx
    cmp r9d, 16
    jae .fast_full
    mov esi, 0xFFFF
    bzhi esi, esi, r9d
    kmovw k3, esi
    kandw k2, k2, k3
.fast_full:
    kortestw k2, k2
    jnz .no_fast
    add ecx, 16
    cmp ecx, edx
    jb .fast_chk
    jmp .neighbour
%endif
.no_fast:
    cmp ebx, [T + TC.ranked]
    jne .search
    cmp [T + IV_RANK + rbx * 4 - 4], eax
    jae .search
    mov r14d, eax
    xor ecx, ecx
    xor esi, esi
.inside:
    mov r9d, [T + IV_RANK + rcx * 4]
    mov eax, [r8 + rcx * 8]
    mov edx, [r11 + r9 * 4]
    sub eax, [r11 + r9 * 4 - 4]
    sub edx, [r8 + rcx * 8 + 4]
    or esi, eax
    or esi, edx
    inc ecx
    cmp ecx, ebx
    jb .inside
    test esi, esi
    jns .neighbour
    mov eax, r14d
.search:
    mov dword [T + TC.ranked], 0
    push r12
    mov r12d, eax
    xor r9d, r9d
    xor ecx, ecx
    xor esi, esi
%ifdef AVX2
%define WINDOW 8
%macro LOAD_WINDOW 0
    vmovdqu ymm0, [r11 + r9 * 4]
    mov eax, r12d
    sub eax, r9d
    vmovd xmm3, eax
    vpbroadcastd ymm3, xmm3
    vpcmpgtd ymm3, ymm3, [iota]
%endmacro
%else
%define WINDOW 16
%macro LOAD_WINDOW 0
    vmovdqu32 zmm0, [r11 + r9 * 4]
    mov eax, r12d
    sub eax, r9d
    mov edx, WINDOW
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFFFF
    bzhi edx, edx, eax
    kmovw k4, edx
%endmacro
%endif
    LOAD_WINDOW
.own:
    lea edx, [r9 + WINDOW]
    cmp edx, r12d
    jae .placed
    mov eax, [r8 + rcx * 8]
    cmp [r11 + r9 * 4 + WINDOW * 4 - 4], eax
    jg .placed
    add r9d, WINDOW
    LOAD_WINDOW
    jmp .own
.placed:
%ifdef AVX2
    vpbroadcastd ymm1, [r8 + rcx * 8]
    vpbroadcastd ymm2, [r8 + rcx * 8 + 4]
    vpcmpgtd ymm1, ymm0, ymm1
    vpcmpgtd ymm2, ymm2, ymm0
    vpandn ymm1, ymm1, ymm3
    vpand ymm2, ymm2, ymm3
    vmovmskps eax, ymm1
    vmovmskps edx, ymm2
%else
    vpcmpd k2{k4}, zmm0, [r8 + rcx * 8]{1to16}, LE
    vpcmpd k3{k4}, zmm0, [r8 + rcx * 8 + 4]{1to16}, LT
    kmovw eax, k2
    kmovw edx, k3
%endif
    cmp eax, edx
    jne .clipped
    mov rdx, [r8 + rcx * 8]
    mov [r10 + rsi * 8], rdx
    popcnt eax, eax
    lea r14d, [r9 + rax]
    mov [T + IV_RANK + rsi * 4], r14d
    and eax, 1
    mov r14, rdx
    shr r14, 32
    cmp r14d, edx
    mov edx, 0
    cmovle eax, edx
    add esi, eax
.own_next:
    inc ecx
    cmp ecx, ebx
    jb .own
    pop r12
    mov eax, [T + TC.ranked]
    lea eax, [rsi + rax]
    mov [T + TC.ranked], eax
    jmp .crossed
.clipped:
    mov dword [T + TC.ranked], 0x80000000
    popcnt eax, eax
    popcnt edx, edx
    add eax, r9d
    add edx, r9d
    mov r14d, [r8 + rcx * 8 + 4]
.further:
    cmp edx, r12d
    jae .ranked
    cmp [r11 + rdx * 4], r14d
    jge .ranked
    inc edx
    jmp .further
.ranked:
    cmp edx, eax
    jb .own_next
    push rdi
    test eax, 1
    jz .pieces
    mov edi, [r8 + rcx * 8]
    mov [r10 + rsi * 8], edi
    mov edi, [r11 + rax * 4]
    mov [r10 + rsi * 8 + 4], edi
    inc esi
    inc eax
.pieces:
    cmp eax, edx
    jae .pieced
    mov edi, [r11 + rax * 4]
    mov [r10 + rsi * 8], edi
    inc eax
    cmp eax, edx
    mov r14d, [r8 + rcx * 8 + 4]
    cmovb r14d, [r11 + rax * 4]
    mov [r10 + rsi * 8 + 4], r14d
    inc eax
    cmp r14d, edi
    jle .pieces
    inc esi
    jmp .pieces
.pieced:
    pop rdi
    jmp .own_next
.uneven:
    mov dword [T + TC.ranked], 0
    xor ecx, ecx
    xor esi, esi
    cmp r14d, r12d
    jae .crossed
.cross:
    mov eax, [r8 + rcx * 8]
    mov edx, [rdi + r14 * 4]
    cmp eax, edx
    cmovl eax, edx
    mov [r10 + rsi * 8], eax
    mov edx, [r8 + rcx * 8 + 4]
    cmp edx, [rdi + r14 * 4 + 4]
    jl .own_ends
    mov edx, [rdi + r14 * 4 + 4]
    add r14d, 2
    jmp .ends
.own_ends:
    inc ecx
.ends:
    mov [r10 + rsi * 8 + 4], edx
    cmp edx, eax
    setg al
    movzx eax, al
    add esi, eax
    cmp ecx, ebx
    jae .crossed
    cmp r14d, r12d
    jb .cross
.crossed:
    mov ebx, esi
    xchg r8, r10
    test ebx, ebx
    jnz .neighbour
.empty_pop:
    xor ebx, ebx
    jmp .inner_pop
.flanks:
    sub ecx, [T + TC.save + 56]
    cmp ecx, 2
    jae .inner_pop
    mov edx, [T + TC.save + 68]
    test edx, edx
    jz .inner_pop
    mov rsi, [T + TC.save + 40]
    inc dword [T + TC.save + 64]
    dec ecx
    or ecx, 1
    imul ecx, edx
    add ecx, [T + TC.save + 24]
    jmp .project
.inner_pop:
    pop r12
    jmp .inner_done
.bare:
    cmp dword [T + TC.scoring], 0
    je .inner_done
    mov rsi, [T + TC.save + 48]
    mov ecx, [T + TC.save + 24]
    sub ecx, [rsi]
    cmp ecx, [rsi + 4]
    jae .inner_done
    mov edi, [rsi + 4]
    lea rdi, [rsi + rdi * 4 + 12]
    mov r11d, [rsi + rcx * 4 + 12]
    mov ecx, [rsi + rcx * 4 + 8]
    mov eax, r11d
    sub eax, ecx
    test eax, 1
    jnz .inner_done
    xor edx, edx
.held:
    lea rax, [rdx + rdx]
    mov r9d, [r12 + rax * 8]
    mov r9d, [T + RAW_SRC + r9 * 4]
    cmp dword [T + RAW_Y + r9 * 4], 0
    jl .inner_done
    mov r14d, [r12 + rax * 8 + 4]
    mov esi, [r12 + rax * 8 + 12]
.below_pair:
    cmp ecx, r11d
    jae .inner_done
    cmp [rdi + rcx * 4 + 4], r14d
    jg .below_found
    add ecx, 2
    jmp .below_pair
.below_found:
    cmp [rdi + rcx * 4], r14d
    jg .inner_done
    cmp [rdi + rcx * 4 + 4], esi
    jl .inner_done
    inc edx
    cmp edx, r13d
    jb .held
    jmp .line_next
.inner_done:
    mov [T + TC.save + 72], r8
    mov [T + TC.save + 88], ebx
    xor r14d, r14d
    mov dword [T + TC.owner], 0
    vpxor ymm0, ymm0, ymm0
    vmovdqu [T + TC.save + 120], ymm0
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
    cmp r14d, [T + TC.save + 88]
    jae .interval_end
    mov eax, [rdi + r14 * 8]
    cmp eax, [T + TC.save + 100]
    jge .current
    inc r14d
    jmp .sub
.current:
    cmp eax, [T + TC.save + 92]
    jge .interval_end
    mov r11d, [rdi + r14 * 8 + 4]
    inc r14d
    cmp r11d, [T + TC.save + 92]
    jne .merge
    cmp eax, r8d
    jne .merge
    cmp dword [T + TC.idle], 0
    jne .interval_next
.merge:
    cmp r14d, [T + TC.save + 88]
    jae .last_inner
    mov ecx, [rdi + r14 * 8]
    cmp ecx, [T + TC.save + 92]
    jge .last_inner
    sub ecx, r11d
    cmp ecx, [shell_least]
    jge .not_last
    mov r11d, [rdi + r14 * 8 + 4]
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
    sub r11d, [T + TC.save + 104]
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
    add eax, [T + TC.save + 104]
.sized:
    mov ecx, r11d
    sub ecx, eax
    cmp dword [T + TC.grounded], 0
    je .cantilever
    cmp ecx, [T + TC.anchor]
    jge .cantilever
    cmp eax, [T + TC.save + 100]
    jne .sub
    cmp r11d, [T + TC.save + 92]
    jne .sub
.cantilever:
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

fit_bridge_rows:
    mov eax, [T + TC.dir]
    cmp eax, 2
    jb .done
    mov esi, [axis_step]
    mov edi, [T + TC.jbase]
    imul edi, esi
    mov [T + TC.save + 108], edi
    mov [T + TC.save + 112], esi
    mov r12d, [T + TC.nlines]
    test r12d, r12d
    jz .done
    mov rdi, [T + TC.core]
    cmp dword [rdi + SET.nc], 1
    jne .done
    mov rcx, [rdi + SET.cn]
    cmp dword [rcx], 4
    jne .done
    mov rcx, [rdi + SET.cs]
    xor eax, 3
    mov rdi, [rdi + SET.x + rax * 8]
    mov ecx, [rcx]
    lea rdi, [rdi + rcx * 4]
    mov r10d, [rdi]
    mov r11d, [rdi + 8]
    cmp r10d, r11d
    jl .ordered
    xchg r10d, r11d
.ordered:
    mov eax, [rdi + 4]
    mov edx, [rdi + 12]
    cmp eax, edx
    jl .edges
    xchg eax, edx
.edges:
    sub eax, r10d
    sub edx, r11d
    add eax, 100
    add edx, 100
    cmp eax, 200
    ja .done
    cmp edx, 200
    ja .done
    mov r8d, [T + LINE_SOLID + 4]
    mov r9d, [T + TC.nsolid]
    test r8d, r8d
    jz .done
    mov eax, r8d
    imul rax, r12
    cmp rax, r9
    jne .done
    mov ecx, r8d
.bridge:
    dec ecx
    cmp dword [T + SO_KIND + rcx * 4], ROLE_BRIDGE
    jne .next
    cmp dword [T + SO_IB + rcx * 4], 3
    je .verify
.next:
    test ecx, ecx
    jnz .bridge
    ret
.verify:
    xor ecx, ecx
    mov edi, r8d
    cmp edi, r9d
    je .measure
.repeat:
    mov eax, [T + SO_J + rcx * 4]
    inc eax
    cmp eax, [T + SO_J + rdi * 4]
    jne .done
%macro CHECK_ROW 1
    mov eax, [T + %1 + rcx * 4]
    cmp eax, [T + %1 + rdi * 4]
    jne .done
%endmacro
    CHECK_ROW SO_A
    CHECK_ROW SO_B
    CHECK_ROW SO_KIND
    CHECK_ROW SO_IB
%unmacro CHECK_ROW 1
    inc ecx
    inc edi
    cmp edi, r9d
    jb .repeat
.measure:
    sub r11d, r10d
    lea eax, [rsi + rsi * 4]
    shr eax, 2
    cmp r11d, eax
    jb .done
    lea eax, [r11 + rsi - 1]
    xor edx, edx
    div esi
    cmp eax, r12d
    je .fit
    dec eax
    cmp eax, r12d
    jne .done
    lea eax, [r9 + r8]
    cmp eax, SLOTS - 64
    ja .done
.append:
%macro COPY_ROW 1
    mov eax, [T + %1 + rcx * 4]
    mov [T + %1 + rdi * 4], eax
%endmacro
    COPY_ROW SO_A
    COPY_ROW SO_B
    COPY_ROW SO_KIND
    COPY_ROW SO_IB
    COPY_ROW SO_IA
%unmacro COPY_ROW 1
    mov [T + SO_J + rdi * 4], r12d
    inc ecx
    inc edi
    cmp ecx, r9d
    jb .append
    inc r12d
    mov [T + TC.nlines], r12d
    mov [T + TC.nsolid], edi
    mov [T + LINE_SOLID + r12 * 4], edi
.fit:
    vmovsd xmm0, [space_inner]
    vmulsd xmm0, xmm0, [arg_height]
    vdivsd xmm0, xmm0, [pi]
    vsqrtsd xmm0, xmm0, xmm0
    vaddsd xmm0, xmm0, [step_fill]
    vaddsd xmm0, xmm0, xmm0
    vmovsd xmm1, [width_inner]
    cmp dword [opt_walls], 1
    jne .inner
    vmovsd xmm1, [width_outer]
.inner:
    vsubsd xmm0, xmm0, xmm1
    vmulsd xmm0, xmm0, [units]
    vcvtsd2si eax, xmm0
    add eax, r11d
    lea ecx, [r12 + 1]
    mov edx, ecx
    shr edx, 1
    add eax, edx
    xor edx, edx
    div ecx
    mov [T + TC.save + 112], eax
    dec r12d
    imul r12d, eax
    sub r11d, r12d
    sar r11d, 1
    add r10d, r11d
    mov [T + TC.save + 108], r10d
.done:
    ret

put_point:
    cmp dword [T + TC.dir], 2
    jb .diagonal
    mov eax, [T + TC.save + 112]
    imul eax, ecx
    add eax, [T + TC.save + 108]
    mov ecx, edx
    cmp dword [T + TC.dir], 3
    je .xy
    xchg ecx, eax
    jmp .xy
.diagonal:
    mov eax, [T + TC.jbase]
    add eax, ecx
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
%ifidn %2, SO
    mov byte [T + TC.save + 168], 0
%endif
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
    dec edx
    mov eax, [sparse_rate]
    imul rdx, rax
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
%ifidn %2, SO
    mov r9d, [solid_reach]
%else
    mov r9d, [sparse_reach]
%endif
    inc r9d
    mov r10d, -1
.candidate:
    cmp edx, r8d
    jae .picked
    mov eax, [T + TC.kind]
    cmp dword [rsi + rdx * 4], eax
    jne .candidate_next
    mov eax, [rdi + rdx * 4]
    sub eax, r13d
    cmp eax, r9d
    jge .picked
    cmp dword [rsi + rdx * 4], 0
    jl .candidate_next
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
    mov ecx, [T + TC.save + 4]
    mov byte [T + PV_ROLE + rcx - 1], 0
    mov [T + SO_IA + rbp * 4], ecx
    mov ecx, [T + TC.npath]
    not ecx
    mov [T + SO_KIND + rbp * 4], ecx
    lea edx, [r14 * 2 - 1]
    lea eax, [rbp + rdx]
    cmp eax, [T + TC.nsolid]
    jae .link
    add edx, r10d
    lea ecx, [r10 * 2 + r14]
    not ecx
    mov [T + SO_IB + rbp * 4], ecx
    lea ecx, [rdx * 2 + r14]
    xor ecx, -2
    cmp ecx, [T + SO_IB + rax * 4]
    jne .link
    lea rsi, [T + SO_A]
    test r14d, r14d
    jnz .other
    lea rsi, [T + SO_B]
.other:
    cmp r13d, [rsi + rax * 4]
    jne .link
    mov eax, [rdi + r10 * 4]
    cmp eax, [rsi + rdx * 4]
    jne .link
    cmp dword [T + TC.kind], ROLE_ROOF
    jne .later
    lea eax, [rbp + r14 * 2 - 1]
    mov ecx, [T + SO_KIND + rax * 4]
    not ecx
    cmp dword [T + PA_R + rcx * 4], ROLE_ROOF
    je .later
    mov byte [T + PA_SPLIT + rcx], 4
    mov ecx, [T + SO_IA + rax * 4]
    mov byte [T + PV_ROLE + rcx - 1], 1
    jmp .link
.later:
    mov ecx, [T + TC.save + 4]
    mov byte [T + PV_ROLE + rcx - 1], 1
    mov byte [T + TC.save + 168], 4
.link:
%else
    cmp dword [pattern], 1
    je .finish
    cmp dword [T + TC.dir], 2
    jae .finish
    cmp r9d, [sparse_reach]
    jg .finish
    mov eax, [T + SP_J + rbp * 4]
    mov ecx, [T + SP_J + r10 * 4]
    mov eax, [T + LINE_SOLID + rax * 4 + 4]
    mov ecx, [T + LINE_SOLID + rcx * 4]
    mov edx, [rdi + r10 * 4]
    cmp eax, ecx
    jae .clear
    mov r8d, r13d
    mov r9d, edx
    cmp edx, r13d
    cmovl r8d, edx
    cmovl r9d, r13d
    sub r8d, [T + TC.anchor]
    add r9d, [T + TC.anchor]
.check:
    cmp r9d, [T + SO_A + rax * 4]
    jl .next
    cmp r8d, [T + SO_B + rax * 4]
    jle .finish
.next:
    inc eax
    cmp eax, ecx
    jb .check
.clear:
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
%ifidn %2, SO
    mov dl, [T + TC.save + 168]
    mov [T + PA_SPLIT + rax - 1], dl
%endif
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
    mov ecx, [T + SP_J + r10 * 4]
    call put_point
    dec dword [T + TC.save + 4]
    vmovd xmm10, eax
    vpinsrd xmm10, xmm10, ecx, 1
    vcvtdq2pd xmm10, xmm10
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
    vmovapd xmm1, xmm10
    vsubpd xmm2, xmm1, xmm0
    call .slope
    vaddsd xmm3, xmm3, xmm2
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
    je .back_end
    cmp eax, r14d
    cmove eax, r11d
    dec eax
    jmp .back
.back_end:
    vmovapd xmm1, xmm10
    vsubpd xmm2, xmm1, xmm0
    call .slope
    vaddsd xmm4, xmm4, xmm2
    jmp .back_done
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
