hatch:
    mov [T + TC.dir], eax
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    lea rdi, [T + LEVEL]
    vmovsd FP_SRC, [line_inverse]
    mov rcx, [line_step_d]
    cmp eax, 2
    jb .pitch
    vmovsd FP_SRC, [axis_inverse]
    mov rcx, [axis_step_d]
    cmp eax, 4
    jb .pitch
    vmovsd FP_SRC, [cell_inv]
    mov rcx, [cell_units]
.pitch:
    cmp dword [T + TC.pass], 2
    jne .chosen
    vmovsd FP_SRC, [sample_inv]
    mov rcx, [sample_pitch]
.chosen:
    mov [T + TC.pitch], rcx
%ifdef AVX2
%include "src-avx2/hatch.inc"
%else
    vbroadcastsd zmm31, xmm31
    vpbroadcastd ymm30, [int_bias]
    neg eax
    vpbroadcastd ymm29, eax
    mov dword [T + TC.ncross], 0
    mov dword [T + TC.nlines], 0
    test r12d, r12d
    jnz .some
    mov dword [T + TC.jbase], 0
    lea rax, [T + LINE_FIRST]
    mov qword [rax], 0
    ret
.some:
    vpbroadcastd ymm28, [int_max]
    vpbroadcastd ymm27, [int_min]
    xor ebx, ebx
.level_contour:
    mov ecx, [r10 + rbx * 4]
    mov edx, [r11 + rbx * 4]
    add edx, ecx
.level:
    vmovdqu ymm0, [r8 + rcx * 4]
    vmovdqu ymm1, [r9 + rcx * 4]
    vpaddd ymm3, ymm1, ymm0
    vpsubd ymm2, ymm1, ymm0
    vpaddd ymm2, ymm2, ymm30
    vpmovd2m k1, ymm29
    vmovdqa32 ymm2{k1}, ymm3
    cmp dword [T + TC.dir], 2
    jb .diagonal
    vmovdqa ymm2, ymm1
    cmp dword [T + TC.dir], 3
    jne .diagonal
    vmovdqa ymm2, ymm0
.diagonal:
    vcvtdq2pd zmm2, ymm2
    vmulpd zmm2, zmm2, zmm31
    vrndscalepd zmm2, zmm2, 10
    vcvttpd2dq ymm2, zmm2
    vmovdqu [rdi + rcx * 4], ymm2
    mov eax, edx
    sub eax, ecx
    mov esi, 8
    cmp eax, esi
    cmova eax, esi
    mov esi, 0xFF
    bzhi esi, esi, eax
    kmovb k2, esi
    vpminsd ymm28{k2}, ymm28, ymm2
    vpmaxsd ymm27{k2}, ymm27, ymm2
    add ecx, 8
    cmp ecx, edx
    jbe .level
    inc ebx
    cmp ebx, r12d
    jb .level_contour
    vextracti32x4 xmm0, ymm28, 1
    vpminsd xmm0, xmm0, xmm28
    vpshufd xmm1, xmm0, 0x4E
    vpminsd xmm0, xmm0, xmm1
    vpshufd xmm1, xmm0, 0xB1
    vpminsd xmm0, xmm0, xmm1
    vmovd r14d, xmm0
    vextracti32x4 xmm0, ymm27, 1
    vpmaxsd xmm0, xmm0, xmm27
    vpshufd xmm1, xmm0, 0x4E
    vpmaxsd xmm0, xmm0, xmm1
    vpshufd xmm1, xmm0, 0xB1
    vpmaxsd xmm0, xmm0, xmm1
%endif
    vmovd eax, xmm0
    mov [T + TC.jbase], r14d
    sub eax, r14d
    mov [T + TC.nlines], eax
    cmp eax, LINES - 32
    ja too_complex
    lea rsi, [T + LINE_COUNT]
    lea ecx, [rax + 16]
    shr ecx, 4
    ZERO64
.clear:
    CLEAR64 rsi
    add rsi, 64
    dec ecx
    jns .clear

    xor ebx, ebx
    xor ebp, ebp
.contour:
    mov ecx, [r10 + rbx * 4]
    mov edx, [r11 + rbx * 4]
    add edx, ecx
.scan:
%ifdef AVX2
    vmovdqu ymm0, [rdi + rcx * 4]
    vmovdqu ymm1, [rdi + rcx * 4 + 32]
    vpcmpeqd ymm0, ymm0, [rdi + rcx * 4 + 4]
    vpcmpeqd ymm1, ymm1, [rdi + rcx * 4 + 36]
    vmovmskps eax, ymm0
    vmovmskps esi, ymm1
    shl esi, 8
    or eax, esi
    xor eax, 0xFFFF
    mov esi, edx
    sub esi, ecx
    cmp esi, 16
    jae .full
    bzhi eax, eax, esi
.full:
    test eax, eax
%else
    vmovdqu32 zmm0, [rdi + rcx * 4]
    vpcmpd k1, zmm0, [rdi + rcx * 4 + 4], NE
    mov eax, edx
    sub eax, ecx
    mov esi, 16
    cmp eax, esi
    cmova eax, esi
    mov esi, 0xFFFF
    bzhi esi, esi, eax
    kmovw eax, k1
    and eax, esi
%endif
    jz .scan_next
.edge:
    tzcnt esi, eax
    blsr eax, eax
    add esi, ecx
    push rax
    push rcx
    push rdx
    push rbx
    mov eax, [r8 + rsi * 4]
    mov ecx, [r9 + rsi * 4]
    mov edx, [r8 + rsi * 4 + 4]
    mov ebx, [r9 + rsi * 4 + 4]
    cmp dword [T + TC.dir], 2
    jae .axial
    cmp dword [T + TC.dir], 0
    jne .turned
    sub ecx, eax
    lea r13d, [rax * 2 + rcx]
    lea eax, [rcx + BIAS]
    sub ebx, edx
    lea edx, [rdx * 2 + rbx]
    add ebx, BIAS
    jmp .mapped
.turned:
    lea r13d, [rcx + BIAS]
    sub r13d, eax
    add eax, ecx
    lea ecx, [rbx + BIAS]
    sub ecx, edx
    add ebx, edx
    mov edx, ecx
    jmp .mapped
.axial:
    cmp dword [T + TC.dir], 3
    jne .horizontal
    xchg eax, ecx
    xchg edx, ebx
.horizontal:
    mov r13d, eax
    mov eax, ecx
.mapped:
    vcvtsi2sd xmm0, FP_SRC, r13d
    vcvtsi2sd xmm1, FP_SRC, eax
    vcvtsi2sd xmm2, FP_SRC, edx
    vcvtsi2sd xmm3, FP_SRC, ebx
    vsubsd xmm2, xmm2, xmm0
    vsubsd xmm3, xmm3, xmm1
    vdivsd xmm2, xmm2, xmm3
    mov eax, [rdi + rsi * 4]
    mov ecx, [rdi + rsi * 4 + 4]
    mov edx, eax
    cmp eax, ecx
    cmovg eax, ecx
    cmovg ecx, edx
.line_body:
    vcvtsi2sd xmm4, FP_SRC, eax
    vmulsd xmm4, xmm4, [T + TC.pitch]
    vsubsd xmm4, xmm4, xmm1
    vfmadd213sd xmm4, xmm2, xmm0
    vcvtsd2si edx, xmm4
    mov ebx, eax
    sub ebx, r14d
    lea r13, [T + LINE_COUNT]
    inc dword [r13 + rbx * 4]
    lea r13, [T + CROSS_LINE]
    mov [r13 + rbp * 4], ebx
    shl rdx, 32
    or rdx, rsi
    lea r13, [T + CROSS_KEY]
    mov [r13 + rbp * 8], rdx
    inc ebp
    inc eax
    cmp eax, ecx
    jb .line_body
    pop rbx
    pop rdx
    pop rcx
    pop rax
    cmp ebp, SLOTS - 65536
    ja too_complex
    test eax, eax
    jnz .edge
.scan_next:
    add ecx, 16
    cmp ecx, edx
    jb .scan
    inc ebx
    cmp ebx, r12d
    jb .contour
    mov [T + TC.ncross], ebp

    lea rsi, [T + LINE_COUNT]
    lea rdi, [T + LINE_FIRST]
    mov edx, [T + TC.nlines]
    xor eax, eax
    xor ecx, ecx
.prefix:
    mov [rdi + rcx * 4], eax
    mov r8d, [rsi + rcx * 4]
    mov [rsi + rcx * 4], eax
    add eax, r8d
    inc ecx
    cmp ecx, edx
    jbe .prefix
    lea r8, [T + CROSS_LINE]
    lea r9, [T + CROSS_KEY]
    lea r10, [T + CROSS_SORT]
    xor ecx, ecx
    test ebp, ebp
    jz .sorted
.scatter:
    mov eax, [r8 + rcx * 4]
    mov rdx, [r9 + rcx * 8]
    mov ebx, [rsi + rax * 4]
    mov [r10 + rbx * 8], rdx
    inc ebx
    mov [rsi + rax * 4], ebx
    inc ecx
    cmp ecx, ebp
    jb .scatter
    xor ebx, ebx
.sort_line:
    mov ecx, [rdi + rbx * 4]
    mov edx, [rdi + rbx * 4 + 4]
    lea r8, [r10 + rcx * 8]
    lea r9, [r10 + rdx * 8]
    lea rsi, [r8 + 8]
.insert:
    cmp rsi, r9
    jae .sort_next
    mov rax, [rsi]
    mov rcx, rsi
.shift:
    mov rdx, [rcx - 8]
    cmp rdx, rax
    jbe .place
    mov [rcx], rdx
    sub rcx, 8
    cmp rcx, r8
    jne .shift
.place:
    mov [rcx], rax
    add rsi, 8
    jmp .insert
.sort_next:
    inc ebx
    cmp ebx, [T + TC.nlines]
    jb .sort_line
.sorted:
    ret

persist_hatch:
    mov rdi, [T + TC.persist]
    mov [T + TC.save + 120], rdi
    mov eax, [T + TC.jbase]
    mov [rdi], eax
    mov ecx, [T + TC.nlines]
    mov [rdi + 4], ecx
    lea rsi, [T + LINE_FIRST]
    add rdi, 8
    inc ecx
    rep movsd
    mov ecx, [T + TC.ncross]
    lea rsi, [T + CROSS_SORT]
    test ecx, ecx
    jz .done
.cross:
    mov eax, [rsi + 4]
    mov [rdi], eax
    add rsi, 8
    add rdi, 4
    dec ecx
    jnz .cross
.done:
    add rdi, 67
    and rdi, -64
    mov [T + TC.persist], rdi
    mov rax, [T + TC.save + 120]
    ret
