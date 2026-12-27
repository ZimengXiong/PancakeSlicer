simplify:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    vmovddup xmm14, [T + TC.eps]
    vmovsd xmm13, [T + TC.eps2]
    vmovapd xmm15, [sign_both]
    vxorpd xmm12, xmm12, xmm12
    mov edi, 16
    xor ebx, ebx
    xor r13d, r13d
.contour:
    cmp ebx, r12d
    jae .done
    mov ecx, [r10 + rbx * 4]
    mov ebp, [r11 + rbx * 4]
    inc ebx
    cmp ebp, 3
    jb .contour
    add ebp, ecx
    LOADPT xmm0, r8, r9, rcx
    mov eax, [r8 + rcx * 4]
    mov [r8 + rdi * 4], eax
    mov eax, [r9 + rcx * 4]
    mov [r9 + rdi * 4], eax
    lea r14d, [rdi + 1]
    xor edx, edx
.next:
    inc ecx
    LOADPT xmm2, r8, r9, rcx
.again:
    vsubpd xmm3, xmm2, xmm0
    vmulpd xmm4, xmm3, xmm3
    vhaddpd xmm4, xmm4, xmm4
    test edx, edx
    jz .open
    vshufpd xmm7, xmm3, xmm3, 1
    vmulpd xmm8, xmm5, xmm7
    vmulpd xmm9, xmm6, xmm7
    vhsubpd xmm8, xmm8, xmm8
    vhsubpd xmm9, xmm9, xmm9
    vucomisd xmm8, xmm12
    jb .corner
    vucomisd xmm9, xmm12
    ja .corner
    vucomisd xmm4, xmm11
    jb .corner
.open:
    cmp ecx, ebp
    je .end
    mov eax, ecx
    vucomisd xmm4, xmm13
    jbe .next
    vmovapd xmm11, xmm4
%ifdef AVX2
%include "src-avx2/invlen.inc"
%else
    vrsqrt14sd xmm7, xmm7, xmm4
%endif
    vmulsd xmm7, xmm7, xmm14
    vmovddup xmm7, xmm7
    vshufpd xmm8, xmm3, xmm3, 1
    vmulpd xmm8, xmm8, xmm7
    vaddsubpd xmm10, xmm3, xmm8
    vxorpd xmm8, xmm8, xmm15
    vaddsubpd xmm9, xmm3, xmm8
    test edx, edx
    jnz .narrow
    vmovapd xmm5, xmm9
    vmovapd xmm6, xmm10
    mov edx, 1
    jmp .next
.narrow:
    vshufpd xmm7, xmm9, xmm9, 1
    vmulpd xmm7, xmm7, xmm5
    vhsubpd xmm7, xmm7, xmm7
    vucomisd xmm7, xmm12
    jbe .keep_lo
    vmovapd xmm5, xmm9
.keep_lo:
    vshufpd xmm7, xmm6, xmm6, 1
    vmulpd xmm7, xmm7, xmm10
    vhsubpd xmm7, xmm7, xmm7
    vucomisd xmm7, xmm12
    jbe .next
    vmovapd xmm6, xmm10
    jmp .next
.corner:
    LOADPT xmm0, r8, r9, rax
    mov esi, [r8 + rax * 4]
    mov [r8 + r14 * 4], esi
    mov esi, [r9 + rax * 4]
    mov [r9 + r14 * 4], esi
    inc r14d
    xor edx, edx
    jmp .again
.end:
    mov ecx, r14d
    sub ecx, edi
    vucomisd xmm4, xmm13
    ja .count
    dec ecx
.count:
    cmp ecx, 3
    jb .contour
    lea edx, [rdi + rcx]
    mov esi, [r8 + rdi * 4]
    mov [r8 + rdx * 4], esi
%ifndef AVX2
    vpbroadcastd zmm20, esi
%endif
    mov esi, [r8 + rdx * 4 - 4]
    mov [r8 + rdi * 4 - 4], esi
    mov esi, [r9 + rdi * 4]
    mov [r9 + rdx * 4], esi
%ifndef AVX2
    vpbroadcastd zmm21, esi
%endif
    mov esi, [r9 + rdx * 4 - 4]
    mov [r9 + rdi * 4 - 4], esi
%ifdef AVX2
%include "src-avx2/area.inc"
%else
    vpxord zmm22, zmm22, zmm22
    mov esi, edi
.area:
    mov eax, edx
    sub eax, esi
    mov r14d, 8
    cmp eax, r14d
    cmova eax, r14d
    mov r14d, 0xFF
    bzhi r14d, r14d, eax
    kmovb k1, r14d
    vmovdqu32 ymm16, [r8 + rsi * 4]
    vmovdqu32 ymm17, [r9 + rsi * 4]
    vmovdqu32 ymm18, [r8 + rsi * 4 + 4]
    vmovdqu32 ymm19, [r9 + rsi * 4 + 4]
    vpsubd ymm16, ymm16, ymm20
    vpsubd ymm17, ymm17, ymm21
    vpsubd ymm18, ymm18, ymm20
    vpsubd ymm19, ymm19, ymm21
    vcvtdq2pd zmm16, ymm16
    vcvtdq2pd zmm17, ymm17
    vcvtdq2pd zmm18, ymm18
    vcvtdq2pd zmm19, ymm19
    vmulpd zmm16, zmm16, zmm19
    vfnmadd231pd zmm16, zmm17, zmm18
    vaddpd zmm22{k1}, zmm22, zmm16
    add esi, 8
    cmp esi, edx
    jb .area
    vextractf64x4 ymm16, zmm22, 1
    vaddpd ymm16, ymm16, ymm22
    vextractf64x2 xmm17, ymm16, 1
    vaddpd xmm16, xmm16, xmm17
    vunpckhpd xmm17, xmm16, xmm16
    vaddsd xmm16, xmm16, xmm17
    vandpd xmm16, xmm16, [abs_mask]
    vucomisd xmm16, [T + TC.min_area]
%endif
    jb .contour
    mov [r10 + r13 * 4], edi
    mov [r11 + r13 * 4], ecx
    inc r13d
    lea edi, [rdx + 17]
    and edi, -16
    jmp .contour
.done:
    mov rsi, r10
    mov eax, r13d
    mov ecx, edi
    ret

%macro SIMPLIFY 1
    lea rsi, [T + TC.%1]
    call simplify
    mov [T + TC.%1 + SET.nc], eax
    mov [T + TC.%1 + SET.ns], ecx
%endmacro

make_blocks:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov r12d, [rsi + SET.nc]
    mov ecx, [rsi + SET.ns]
    shr ecx, 4
    mov [T + TC.nblocks], ecx
%ifdef AVX2
%include "src-avx2/blocks.inc"
%else
    vpbroadcastd zmm30, [int_max]
    vpbroadcastd zmm31, [int_min]
    vpxord zmm29, zmm29, zmm29
    lea rdi, [rbx]
    add ecx, 15
    shr ecx, 4
.fill:
    vmovdqa64 [rdi + B_X0], zmm30
    vmovdqa64 [rdi + B_Y1], zmm31
    vmovdqa64 [rdi + B_MASK], zmm29
    add rdi, 64
    dec ecx
    jnz .fill
    xor ebp, ebp
.contour:
    cmp ebp, r12d
    jae .done
    mov edx, [r10 + rbp * 4]
    mov r13d, [r11 + rbp * 4]
    add r13d, edx
    inc ebp
.block:
    mov ecx, r13d
    sub ecx, edx
    mov eax, 16
    cmp ecx, eax
    cmova ecx, eax
    mov eax, 0xFFFF
    bzhi eax, eax, ecx
    kmovw k1, eax
    mov edi, edx
    shr edi, 4
    mov [rbx + rdi * 4 + B_MASK], eax
    mov eax, [r9 + rdx * 4]
    mov [rbx + rdi * 4 + B_YS], eax
    add ecx, edx
    mov eax, [r9 + rcx * 4]
    mov [rbx + rdi * 4 + B_YE], eax
    vmovdqu32 zmm0, [r8 + rdx * 4]
    vmovdqu32 zmm1, [r8 + rdx * 4 + 4]
    vmovdqa32 zmm2, zmm30
    vmovdqa32 zmm3, zmm31
    vpminsd zmm2{k1}, zmm0, zmm1
    vpmaxsd zmm3{k1}, zmm0, zmm1
    vmovdqu32 zmm0, [r9 + rdx * 4]
    vmovdqu32 zmm1, [r9 + rdx * 4 + 4]
    vmovdqa32 zmm4, zmm30
    vmovdqa32 zmm5, zmm31
    vpminsd zmm4{k1}, zmm0, zmm1
    vpmaxsd zmm5{k1}, zmm0, zmm1
    HMINSD mm2, mm6
    HMAXSD mm3, mm6
    HMINSD mm4, mm6
    HMAXSD mm5, mm6
    vmovd [rbx + rdi * 4 + B_X0], xmm2
    vmovd [rbx + rdi * 4 + B_X1], xmm3
    vmovd [rbx + rdi * 4 + B_Y0], xmm4
    vmovd [rbx + rdi * 4 + B_Y1], xmm5
%endif
    add edx, 16
    cmp edx, r13d
    jb .block
    jmp .contour
.done:
    ret

raw_offset:
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov r10, [rsi + SET.cs]
    mov r11, [rsi + SET.cn]
    mov eax, [rsi + SET.nc]
    mov [T + TC.save], eax
    xor ebx, ebx
    mov dword [T + TC.setRaw + SET.nc], 0
    mov dword [T + TC.setRaw + SET.ns], 16
%ifndef AVX2
    vbroadcastsd zmm31, [T + TC.offset]
    vbroadcastsd zmm30, [one]
    vpbroadcastd ymm28, [jitter_mul]
%endif
    mov eax, [T + TC.tries]
    mov ecx, 1
    cmp eax, ecx
    cmova eax, ecx
    shl eax, 4
    lea rcx, [jitter_table]
%ifdef AVX2
    vmovdqu xmm0, [rcx + rax]
    vmovdqu [T + TC.jitter], xmm0
%else
    vmovdqu32 xmm21, [rcx + rax]
    vmovdqu32 [T + TC.jitter], xmm21
    vpbroadcastd ymm27, [T + TC.jitter + 8]
    vpbroadcastd ymm26, [T + TC.jitter + 12]
    vpbroadcastd ymm29, [T + TC.jitter]
    vpbroadcastd ymm20, [T + TC.jitter + 4]
    vmovdqu32 ymm25, [iota]
    vbroadcastsd zmm24, [bevel_cos]
    vbroadcastsd zmm23, [spike_cos]
    vpxord zmm22, zmm22, zmm22
%endif
.contour:
    cmp ebx, [T + TC.save]
    jae .done
    mov r12d, [r10 + rbx * 4]
    mov r13d, [r11 + rbx * 4]
    add r13d, r12d
    inc ebx
    mov ecx, r12d
%ifdef AVX2
    vbroadcastsd ymm15, [one]
%endif
    lea rdi, [T + UX]
    lea rbp, [T + UY]
    lea r14, [T + LEN]
.direction:
%ifdef AVX2
%include "src-avx2/direction.inc"
%else
    vmovdqu ymm0, [r8 + rcx * 4 + 4]
    vmovdqu ymm1, [r9 + rcx * 4 + 4]
    vpsubd ymm0, ymm0, [r8 + rcx * 4]
    vpsubd ymm1, ymm1, [r9 + rcx * 4]
    vcvtdq2pd zmm0, ymm0
    vcvtdq2pd zmm1, ymm1
    vmulpd zmm2, zmm0, zmm0
    vfmadd231pd zmm2, zmm1, zmm1
    vsqrtpd zmm2, zmm2
    vdivpd zmm3, zmm30, zmm2
    vmulpd zmm0, zmm0, zmm3
    vmulpd zmm1, zmm1, zmm3
    vmovupd [rdi + rcx * 8], zmm0
    vmovupd [rbp + rcx * 8], zmm1
    vmovupd [r14 + rcx * 8], zmm2
    vcvtpd2ps ymm0, zmm0
    vcvtpd2ps ymm1, zmm1
    vcvtpd2ps ymm2, zmm2
    lea rax, [T + FX]
    vmovups [rax + rcx * 4], ymm0
    lea rax, [T + FY]
    vmovups [rax + rcx * 4], ymm1
    lea rax, [T + FL]
    vmovups [rax + rcx * 4], ymm2
    add ecx, 8
%endif
    cmp ecx, r13d
    jb .direction
    mov rax, [rdi + r13 * 8 - 8]
    mov [rdi + r12 * 8 - 8], rax
    mov rax, [rbp + r13 * 8 - 8]
    mov [rbp + r12 * 8 - 8], rax
    mov rax, [r14 + r13 * 8 - 8]
    mov [r14 + r12 * 8 - 8], rax

    mov esi, [T + TC.setRaw + SET.ns]
    mov [T + TC.save + 8], esi
    mov ecx, r12d
.corner:
%ifdef AVX2
%include "src-avx2/corners.inc"
%else
    vmovupd zmm0, [rdi + rcx * 8 - 8]
    vmovupd zmm1, [rbp + rcx * 8 - 8]
    vmovupd zmm2, [rdi + rcx * 8]
    vmovupd zmm3, [rbp + rcx * 8]
    vmulpd zmm4, zmm0, zmm2
    vfmadd231pd zmm4, zmm1, zmm3
    vmulpd zmm5, zmm0, zmm3
    vfnmadd231pd zmm5, zmm1, zmm2
    vaddpd zmm6, zmm4, zmm30
    vcmppd k4, zmm31, zmm22, 4
    vdivpd zmm7{k4}{z}, zmm31, zmm6
    vaddpd zmm8, zmm1, zmm3
    vaddpd zmm9, zmm0, zmm2
    vcvtdq2pd zmm10, [r8 + rcx * 4]
    vcvtdq2pd zmm11, [r9 + rcx * 4]
    vmovapd zmm12, zmm10
    vmovapd zmm13, zmm11
    vfnmadd231pd zmm12, zmm7, zmm8
    vfmadd231pd zmm13, zmm7, zmm9
    vmulpd zmm14, zmm7, zmm5
    vcmppd k1, zmm14, zmm22, 14
    vpandq zmm14, zmm14, [abs_mask]{1to8}
    vmovupd zmm15, [r14 + rcx * 8 - 8]
    vminpd zmm15, zmm15, [r14 + rcx * 8]
    vcmppd k2{k1}, zmm14, zmm15, 2
    vcmppd k2{k2}, zmm4, zmm23, 13
    vcmppd k3, zmm4, zmm24, 13
    kandnb k3, k1, k3
    korb k2, k2, k3
    vcmppd k3, zmm31, zmm22, 0
    korb k2, k2, k3
    mov eax, r13d
    sub eax, ecx
    mov edx, 8
    cmp eax, edx
    cmova eax, edx
    mov edx, 0xFF
    bzhi edx, edx, eax
    kmovb eax, k2
    and eax, edx
    cmp eax, edx
    jne .mixed
    vcvtpd2dq ymm12, zmm12
    vcvtpd2dq ymm13, zmm13
    mov eax, esi
    add eax, [T + TC.seed]
    vpbroadcastd ymm16, eax
    vpaddd ymm16, ymm16, ymm25
    vpmulld ymm16, ymm16, ymm28
    vpsrlvd ymm17, ymm16, ymm29
    vpsrlvd ymm18, ymm16, ymm20
    vpandd ymm18, ymm18, ymm27
    vpsubd ymm17, ymm17, ymm26
    vpsubd ymm18, ymm18, ymm26
    vpaddd ymm12, ymm12, ymm17
    vpaddd ymm13, ymm13, ymm18
    lea rax, [T + RAW_X]
    vmovdqu [rax + rsi * 4], ymm12
    lea rax, [T + RAW_Y]
    vmovdqu [rax + rsi * 4], ymm13
    vpbroadcastd ymm17, ecx
    vpaddd ymm17, ymm17, ymm25
    lea rax, [T + RAW_SRC]
    vmovdqu32 [rax + rsi * 4], ymm17
    popcnt edx, edx
    add esi, edx
    add ecx, 8
    cmp ecx, r13d
    jb .corner
    jmp .finish
.mixed:
    vmovupd [T + SCRATCH], zmm12
    vmovupd [T + SCRATCH + 64], zmm13
%endif
    mov [T + TC.save + 16], eax
    mov [T + TC.save + 20], edx
    xor edx, edx
.lane:
    bt dword [T + TC.save + 16], edx
    jnc .complex
    vmovsd xmm0, [T + SCRATCH + rdx * 8]
    vmovsd xmm1, [T + SCRATCH + 64 + rdx * 8]
    call .store
    jmp .lane_next
.complex:
    vmovsd xmm2, [rdi + rcx * 8 - 8]
    vmovsd xmm3, [rbp + rcx * 8 - 8]
    vmovsd xmm4, [rdi + rcx * 8]
    vmovsd xmm5, [rbp + rcx * 8]
    vcvtsi2sd xmm6, FP_TEMP, dword [r8 + rcx * 4]
    vcvtsi2sd xmm7, FP_TEMP, dword [r9 + rcx * 4]
    vmovsd xmm8, [T + TC.offset]
    vfnmadd213sd xmm3, xmm8, xmm6
    vfmadd213sd xmm2, xmm8, xmm7
    vfnmadd213sd xmm5, xmm8, xmm6
    vfmadd213sd xmm4, xmm8, xmm7
    vmovsd xmm9, [rdi + rcx * 8 - 8]
    vmovsd xmm10, [rbp + rcx * 8 - 8]
    vmovsd xmm11, [rdi + rcx * 8]
    vmovsd xmm12, [rbp + rcx * 8]
    vmulsd xmm13, xmm9, xmm12
    vfnmadd231sd xmm13, xmm10, xmm11
    vmulsd xmm14, xmm13, xmm8
    vxorpd xmm15, xmm15, xmm15
    vucomisd xmm14, xmm15
    jbe .outer
    vmovapd xmm0, xmm3
    vmovapd xmm1, xmm2
    call .store
    vmovapd xmm0, xmm6
    vmovapd xmm1, xmm7
    call .store
    vmovapd xmm0, xmm5
    vmovapd xmm1, xmm4
    call .store
    jmp .lane_next
.outer:
    vmulsd xmm14, xmm9, xmm11
    vfmadd231sd xmm14, xmm10, xmm12
    vaddsd xmm14, xmm14, [one]
    vmaxsd xmm14, xmm14, [tiny]
    vandpd xmm13, xmm13, [abs_mask]
    vdivsd xmm13, xmm13, xmm14
    vmovsd xmm15, [one]
    vmovapd xmm14, xmm15
    vfmadd231sd xmm14, xmm13, xmm13
    vsqrtsd xmm14, xmm14, xmm14
    vaddsd xmm14, xmm14, xmm15
    vdivsd xmm13, xmm13, xmm14
    vandpd xmm8, xmm8, [abs_mask]
    vmulsd xmm13, xmm13, xmm8
    vmovapd xmm0, xmm3
    vmovapd xmm1, xmm2
    vfmadd231sd xmm0, xmm13, xmm9
    vfmadd231sd xmm1, xmm13, xmm10
    call .store
    vmovapd xmm0, xmm5
    vmovapd xmm1, xmm4
    vfnmadd231sd xmm0, xmm13, xmm11
    vfnmadd231sd xmm1, xmm13, xmm12
    call .store
.lane_next:
    inc ecx
    inc edx
    bt dword [T + TC.save + 20], edx
    jc .lane
    cmp ecx, r13d
    jb .corner
.finish:
    mov eax, [T + TC.save + 8]
    mov ecx, esi
    sub ecx, eax
    push r8
    push r9
    push rdi
    lea rdi, [T + TC.setRaw]
    call close_contour
    pop rdi
    pop r9
    pop r8
    jmp .contour
.done:
    ret
.store:
    mov eax, esi
    add eax, [T + TC.seed]
    imul eax, eax, 0x9E3779B1
    push rdx
    push rcx
    mov ecx, [T + TC.jitter]
    shrx edx, eax, ecx
    mov ecx, [T + TC.jitter + 4]
    shrx eax, eax, ecx
    and eax, [T + TC.jitter + 8]
    vcvtsd2si ecx, xmm0
    add edx, ecx
    sub edx, [T + TC.jitter + 12]
    vcvtsd2si ecx, xmm1
    add eax, ecx
    sub eax, [T + TC.jitter + 12]
    lea rcx, [T + RAW_X]
    mov [rcx + rsi * 4], edx
    lea rcx, [T + RAW_Y]
    mov [rcx + rsi * 4], eax
    pop rcx
    pop rdx
    lea rax, [T + RAW_SRC]
    mov [rax + rsi * 4], ecx
    inc esi
    ret

reject_collapsed:
    mov r8, [r12 + SET.x]
    mov r9, [r12 + SET.y]
    mov r10, [r12 + SET.cs]
    mov r11, [r12 + SET.cn]
    mov rax, [T + TC.parent]
    mov r13, [rax + SET.x]
    mov r14, [rax + SET.y]
    vmovsd xmm0, [T + TC.save + 128]
    vmulsd xmm0, xmm0, [half]
    vcvtsd2si ebp, xmm0
    xor ebx, ebx
    xor edi, edi
.loop:
    cmp ebx, [r12 + SET.nc]
    jae .done
    mov eax, [r10 + rbx * 4]
    mov ecx, [r11 + rbx * 4]
    inc ebx
    cmp ecx, 8
    ja .keep
    lea edx, [rcx + rax]
    mov esi, eax
    vmovd xmm0, [r8 + rax * 4]
    vpinsrd xmm0, xmm0, [r9 + rax * 4], 1
    vmovdqa xmm1, xmm0
.bounds:
    vmovd xmm2, [r8 + rsi * 4]
    vpinsrd xmm2, xmm2, [r9 + rsi * 4], 1
    vpminsd xmm0, xmm0, xmm2
    vpmaxsd xmm1, xmm1, xmm2
    inc esi
    cmp esi, edx
    jb .bounds
    vpsubd xmm1, xmm1, xmm0
    vmovd esi, xmm1
    shr esi, 1
    cmp esi, ebp
    ja .keep
    vpextrd esi, xmm1, 1
    shr esi, 1
    cmp esi, ebp
    ja .keep
    vpaddd xmm1, xmm1, xmm0
    vpaddd xmm1, xmm1, xmm0
    vpsrad xmm1, xmm1, 1
    mov rdx, [T + TC.parent]
    mov esi, [rdx + SET.nc]
    push rbx
    push rdi
.parent:
    dec esi
    js .clear
    mov rbx, [rdx + SET.cs]
    mov edi, [rbx + rsi * 4]
    mov rbx, [rdx + SET.cn]
    mov ebx, [rbx + rsi * 4]
.match:
    vmovd xmm0, [r13 + rdi * 4]
    vpinsrd xmm0, xmm0, [r14 + rdi * 4], 1
    vpsubd xmm0, xmm0, xmm1
    vpabsd xmm0, xmm0
    vpshufd xmm2, xmm0, 0xb1
    vpmaxsd xmm2, xmm0, xmm2
    vmovd r8d, xmm2
    cmp r8d, ebp
    mov r8, [r12 + SET.x]
    jb .reject
    inc edi
    dec ebx
    jnz .match
    jmp .parent
.reject:
    pop rdi
    pop rbx
    jmp .loop
.clear:
    pop rdi
    pop rbx
.keep:
    mov [r10 + rdi * 4], eax
    mov [r11 + rdi * 4], ecx
    inc edi
    jmp .loop
.done:
    mov [r12 + SET.nc], edi
    ret
