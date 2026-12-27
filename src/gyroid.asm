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
    mov r14d, eax
    imul r14d, r12d
    mov r13d, eax
.wave:
    lea r8, [T + WAVE_A]
    lea r9, [T + WAVE_B]
    test r13d, 1
    cmovnz r8, r9
    xor ebx, ebx
    mov ebp, [T + TC.npoint]
.sample:
    mov r10d, [r8 + rbx * 4]
    add r10d, r14d
    mov edx, [T + LINE_SPARSE + rbx * 4]
    mov ecx, [T + LINE_SPARSE + rbx * 4 + 4]
.locate:
    cmp edx, ecx
    jae .outside
    cmp r10d, [T + SP_A + rdx * 4]
    jl .outside
    cmp r10d, [T + SP_B + rdx * 4]
    jle .inside
    inc edx
    jmp .locate
.inside:
    mov [T + TC.save + 104], edx
    cmp ebp, [T + TC.npoint]
    jne .regular
    test ebx, ebx
    jz .regular
    mov ecx, [r8 + rbx * 4 - 4]
    add ecx, r14d
    mov esi, -10000
    call .clip
    jmp .next
.regular:
    xor esi, esi
    mov ecx, r10d
    call .point
    jmp .next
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
.outside:
    cmp ebp, [T + TC.npoint]
    je .next
    dec ebp
    dec ebx
    mov edx, [T + TC.save + 104]
    mov ecx, r10d
    mov r10d, [r8 + rbx * 4]
    add r10d, r14d
    mov esi, 10000
    call .clip
    inc ebx
    call .finish
.next:
    inc ebx
    cmp ebx, [T + TC.nlines]
    jb .sample
    call .finish
    inc r13d
    add r14d, r12d
    cmp r14d, [T + TC.wave_hi]
    jl .wave
.done:
    ret
.finish:
    mov esi, [T + TC.npoint]
    mov edx, ebp
    sub edx, esi
    cmp edx, 5
    jb .reset
    mov edi, esi
    mov ecx, esi
.keep:
    mov eax, [T + PV_X + rcx * 4]
    mov [T + PV_X + rdi * 4], eax
    mov eax, [T + PV_Y + rcx * 4]
    mov [T + PV_Y + rdi * 4], eax
    inc edi
    mov eax, ecx
    inc eax
    cmp eax, ebp
    jae .end
    add ecx, 3
    lea eax, [rbp - 1]
    cmp ecx, eax
    cmova ecx, eax
    jmp .keep
.end:
    mov edx, edi
    sub edx, esi
    mov ecx, ROLE_SPARSE
    vcvtsd2ss xmm0, xmm0, [width_inner]
    call add_path
.reset:
    mov ebp, [T + TC.npoint]
    ret
