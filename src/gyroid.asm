wave_plan:
    vmovsd xmm0, [space_inner]
    vmulsd xmm0, xmm0, [gyro_factor]
    vdivsd xmm0, xmm0, [arg_infill]
    vmulsd xmm0, xmm0, [units]
    vminsd xmm0, xmm0, [bias_d]
    vcvtsd2si eax, xmm0
    mov [T + TC.wave_pitch], eax
    mov ecx, [T + TC.layer]
    imul ecx, [height_um]
    add ecx, [first_um]
    imul ecx, ecx, 100
    vcvtsi2sd xmm1, xmm1, ecx
    vmulsd xmm1, xmm1, [pi]
    vdivsd xmm1, xmm1, xmm0
    vmovsd [T + TC.wave_s], xmm1
    fld qword [T + TC.wave_s]
    fsincos
    fstp qword [T + TC.wave_c]
    fstp qword [T + TC.wave_s]
    vmovsd xmm1, [T + TC.wave_c]
    vmovsd xmm2, [T + TC.wave_s]
    vandpd xmm1, xmm1, [abs_mask]
    vandpd xmm2, xmm2, [abs_mask]
    vucomisd xmm1, xmm2
    mov eax, 2
    adc eax, 0
    xor eax, 1
    mov [T + TC.wave_axis], eax
    ret

%ifdef AVX2
%include "src-avx2/gyroid.inc"
%else
%macro SINE 1
    vmulpd zmm3, %1, [inv_two_pi]{1to8}
    vrndscalepd zmm3, zmm3, 8
    vfnmadd231pd %1, zmm3, [two_pi]{1to8}
    vpandq zmm4, %1, zmm31
    vpandnq %1, zmm31, %1
    vsubpd zmm3, zmm29, %1
    vminpd %1, %1, zmm3
    vmulpd zmm3, %1, %1
    vbroadcastsd zmm5, [sin_coeff + 48]
%assign c 5
%rep 6
    vfmadd213pd zmm5, zmm3, [sin_coeff + c * 8]{1to8}
%assign c c - 1
%endrep
    vmulpd %1, %1, zmm5
    vpxorq %1, %1, zmm4
%endmacro

%macro ARCSINE 1
    vpandq zmm4, %1, zmm31
    vpandnq %1, zmm31, %1
    vminpd %1, %1, zmm28
    vcmppd k1, %1, zmm27, GT
    vmulpd zmm3, %1, %1
    vsubpd zmm5, zmm28, %1
    vmulpd zmm3{k1}, zmm5, zmm27
    vsqrtpd %1{k1}, zmm3
    vbroadcastsd zmm5, [asin_coeff + 64]
%assign c 7
%rep 8
    vfmadd213pd zmm5, zmm3, [asin_coeff + c * 8]{1to8}
%assign c c - 1
%endrep
    vmulpd %1, %1, zmm5
    vaddpd zmm5, %1, %1
    vsubpd %1{k1}, zmm30, zmm5
    vpxorq %1, %1, zmm4
%endmacro

wave_table:
    vbroadcastsd zmm31, [sign_both]
    vbroadcastsd zmm30, [pi2]
    vbroadcastsd zmm29, [pi]
    vbroadcastsd zmm28, [one]
    vbroadcastsd zmm27, [half]
    vbroadcastsd zmm26, [T + TC.wave_c]
    vbroadcastsd zmm25, [T + TC.wave_s]
    vpxorq zmm24, zmm24, zmm24
    cmp dword [T + TC.wave_axis], 3
    je .horizontal
    vmovapd zmm24, zmm30
    vmovapd zmm0, zmm26
    vpxorq zmm26, zmm25, zmm31
    vmovapd zmm25, zmm0
.horizontal:
    vpandq zmm23, zmm26, zmm31
    vpxorq zmm23, zmm23, zmm31
    vmulpd zmm26, zmm26, zmm26
    vcvtsi2sd xmm22, xmm22, dword [T + TC.wave_pitch]
    vdivsd xmm22, xmm22, [pi]
    vbroadcastsd zmm22, xmm22
    vbroadcastsd zmm21, [sample_pitch]
    vdivpd zmm21, zmm21, zmm22
    vpbroadcastd ymm20, [T + TC.jbase]
    vpaddd ymm20, ymm20, [iota]
    mov eax, 8
    vpbroadcastd ymm19, eax
    xor ecx, ecx
.block:
    vcvtdq2pd zmm0, ymm20
    vmulpd zmm0, zmm0, zmm21
    vaddpd zmm1, zmm0, zmm30
    SINE zmm0
    SINE zmm1
    cmp dword [T + TC.wave_axis], 3
    je .solve
    vmovapd zmm2, zmm0
    vmovapd zmm0, zmm1
    vmovapd zmm1, zmm2
.solve:
    vmovapd zmm2, zmm26
    vfmadd231pd zmm2, zmm0, zmm0
    vsqrtpd zmm2, zmm2
    vdivpd zmm2, zmm28, zmm2
    vmulpd zmm0, zmm0, zmm2
    vmulpd zmm1, zmm1, zmm2
    vmulpd zmm1, zmm1, zmm25
    vpxorq zmm0, zmm0, zmm23
    vpxorq zmm1, zmm1, zmm23
    ARCSINE zmm0
    ARCSINE zmm1
    vaddpd zmm0, zmm0, zmm24
    vaddpd zmm2, zmm0, zmm1
    vsubpd zmm0, zmm0, zmm1
    vmulpd zmm2, zmm2, zmm22
    vmulpd zmm0, zmm0, zmm22
    vcvtpd2dq ymm2, zmm2
    vcvtpd2dq ymm0, zmm0
    vmovdqu [T + WAVE_A + rcx * 4], ymm2
    vmovdqu [T + WAVE_B + rcx * 4], ymm0
    vpaddd ymm20, ymm20, ymm19
    add ecx, 8
    cmp ecx, [T + TC.nlines]
    jb .block
    ret
%endif

gyroid:
    mov ecx, [T + TC.nsparse]
    test ecx, ecx
    jz .done
    call wave_table
    mov ecx, [T + TC.nsparse]
    mov eax, 0x7fffffff
    xor edx, edx
.bounds:
    dec ecx
    mov esi, [T + SP_A + rcx * 4]
    mov edi, [T + SP_B + rcx * 4]
    cmp esi, eax
    cmovl eax, esi
    cmp edi, edx
    cmovg edx, edi
    test ecx, ecx
    jnz .bounds
    mov r12d, [T + TC.wave_pitch]
    add edx, r12d
    add edx, r12d
    mov [T + TC.wave_hi], edx
    xor edx, edx
    div r12d
    sub eax, 2
    mov r13d, eax
    and eax, -2
    sub eax, 2
    imul eax, r12d
    mov r14d, eax
    mov ebp, [T + TC.nlines]
    add ebp, 127
    shr ebp, 6
    shl ebp, 3
    mov [T + TC.wave_stride], ebp
    mov eax, [T + TC.wave_hi]
    sub eax, r14d
    xor edx, edx
    div r12d
    add eax, 4
    imul eax, ebp
    mov ecx, eax
    shr ecx, 3
    lea rdi, [T + LEN]
    xor eax, eax
    rep stosq
    mov rax, -1
    xor edx, edx
    lea ecx, [r12 * 2]
    div rcx
    lea rdi, [rax + 1]
    xor ebx, ebx
.interval:
    mov ecx, [T + SP_J + rbx * 4]
    mov r8d, [T + SP_A + rbx * 4]
    mov r9d, [T + SP_B + rbx * 4]
    mov r11d, ecx
    shr r11d, 6
    lea r11, [T + LEN + r11 * 8]
    mov r10d, 1
    shl r10, cl
%macro MAP_WAVES 2
    mov esi, [T + %1 + rcx * 4]
    add esi, r14d
%if %2
    add esi, r12d
%endif
    lea eax, [r8 - 1]
    sub eax, esi
    mul rdi
    lea edx, [rdx * 2 + 2]
    mov eax, edx
    imul eax, r12d
    add eax, esi
    cmp eax, r9d
    jg %%done
%if %2
    inc edx
%endif
    imul edx, ebp
%%mark:
    or [r11 + rdx], r10
    lea eax, [rax + r12 * 2]
    lea edx, [rdx + rbp * 2]
    cmp eax, r9d
    jle %%mark
%%done:
%endmacro
    MAP_WAVES WAVE_A, 0
    MAP_WAVES WAVE_B, 1
    inc ebx
    cmp ebx, [T + TC.nsparse]
    jb .interval
    mov eax, r13d
    and eax, 1
    add eax, 2
    imul eax, ebp
    lea r9, [T + LEN + rax]
    mov r14d, r13d
    imul r14d, r12d
.wave:
    lea r8, [T + WAVE_A]
    lea rax, [T + WAVE_B]
    test r13d, 1
    cmovnz r8, rax
    xor ebx, ebx
.scan:
    cmp ebx, [T + TC.nlines]
    jae .next
    mov eax, ebx
    shr eax, 3
    mov ecx, ebx
    and ecx, 7
    shrx rax, [r9 + rax], rcx
    sub ebx, ecx
    test rax, rax
    jz .skip
    tzcnt rax, rax
    add ebx, ecx
    add ebx, eax
    mov r11d, ebx
.end:
    mov eax, r11d
    shr eax, 3
    mov ecx, r11d
    and ecx, 7
    mov rax, [r9 + rax]
    not rax
    shrx rax, rax, rcx
    test rax, rax
    jnz .found
    sub r11d, ecx
    add r11d, 64
    jmp .end
.skip:
    add ebx, 64
    jmp .scan
.found:
    tzcnt rax, rax
    add r11d, eax
    mov eax, r11d
    sub eax, ebx
    cmp eax, 5
    jb .resume
    mov ebp, [T + TC.npoint]
    mov r10d, [r8 + rbx * 4]
    add r10d, r14d
    test ebx, ebx
    jz .regular
    mov ecx, [r8 + rbx * 4 - 4]
    add ecx, r14d
    mov esi, -10000
    call .locate
    jmp .inner
.regular:
    xor esi, esi
    mov ecx, r10d
    call .point
.inner:
    add ebx, 3
    lea eax, [rbx + 1]
    cmp eax, r11d
    jae .last
    mov r10d, [r8 + rbx * 4]
    add r10d, r14d
    jmp .regular
.last:
    lea ebx, [r11 - 1]
    mov r10d, [r8 + rbx * 4]
    add r10d, r14d
    cmp r11d, [T + TC.nlines]
    jae .open
    mov ecx, [r8 + r11 * 4]
    add ecx, r14d
    mov esi, 10000
    call .locate
    jmp .finish
.open:
    mov ecx, r10d
    xor esi, esi
    call .point
.finish:
    mov esi, [T + TC.npoint]
    mov edx, ebp
    sub edx, esi
    mov ecx, ROLE_SPARSE
    vcvtsd2ss xmm0, xmm0, [width_inner]
    call add_path
.resume:
    lea ebx, [r11 + 1]
    jmp .scan
.next:
    mov eax, [T + TC.wave_stride]
    add r9, rax
    inc r13d
    add r14d, r12d
    cmp r14d, [T + TC.wave_hi]
    jl .wave
.done:
    ret
.locate:
    mov edx, [T + LINE_SPARSE + rbx * 4]
    dec edx
.seek:
    inc edx
    cmp r10d, [T + SP_B + rdx * 4]
    jg .seek
.clip:
    mov eax, [T + SP_A + rdx * 4]
    cmp ecx, eax
    jl .cut
    mov eax, [T + SP_B + rdx * 4]
    cmp ecx, eax
    jg .cut
    add ecx, r10d
    sar ecx, 1
    sar esi, 1
    jmp .point
.cut:
    sub ecx, r10d
    mov edi, eax
    sub eax, r10d
    imul eax, esi
    cdq
    idiv ecx
    mov esi, eax
    mov ecx, edi
.point:
    mov eax, [T + TC.jbase]
    add eax, ebx
    imul eax, eax, 10000
    add eax, esi
    cmp dword [T + TC.wave_axis], 3
    je .xy
    xchg eax, ecx
.xy:
    cmp ebp, POINTS - 64
    ja too_complex
    mov [T + PV_X + rbp * 4], eax
    mov [T + PV_Y + rbp * 4], ecx
    inc ebp
    ret
