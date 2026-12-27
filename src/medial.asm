medial:
    cmp dword [T + TC.dropped], 0
    jne .work
    ret
.work:
    mov rsi, [T + TC.src]
    lea rbx, [T + SRC_BLOCKS]
    call make_blocks
    mov dword [T + TC.nmed], 0
    mov dword [T + TC.med_start], 0
    mov dword [T + TC.md_hit], -1
    vmovsd xmm0, [T + TC.md_max]
    vmulsd xmm0, xmm0, [half]
    vsubsd xmm1, xmm0, [tie_reach]
    vaddsd xmm0, xmm0, [tie_reach]
    vmovsd [T + TC.md_rmax], xmm0
    vmovsd [T + TC.md_tie], xmm1
    mov dword [T + TC.nblocks_core], 0
    mov dword [T + TC.contour], 0
.contour:
    mov eax, [T + TC.contour]
    mov rsi, [T + TC.src]
    cmp eax, [rsi + SET.nc]
    jae .done
    inc dword [T + TC.contour]
    mov r8, [rsi + SET.cs]
    mov r9, [rsi + SET.cn]
    mov r13d, [r8 + rax * 4]
    mov r14d, [r9 + rax * 4]
    add r14d, r13d
    mov [T + TC.lo], r13d
    mov [T + TC.hi], r14d
    mov eax, [T + TC.npath]
    mov [T + TC.save + 40], eax
    mov rax, [plus_inf_d]
    mov [T + TC.md_since], rax
    mov r12d, r13d
.edge:
    lea r8, [T + FLAG]
%ifdef AVX2
    test byte [r8 + r12], 1
%else
    vmovdqu8 zmm0, [r8 + r12]
    vptestmb k1, zmm0, zmm0
    kmovq rax, k1
    test al, 1
%endif
    jnz .flagged
    call flush_medial
    mov rax, [plus_inf_d]
    mov [T + TC.md_since], rax
    lea r8, [T + FLAG]
%ifdef AVX2
    vpxor xmm0, xmm0, xmm0
    vpcmpeqb ymm0, ymm0, [r8 + r12]
    vpmovmskb eax, ymm0
    not eax
    tzcnt edx, eax
%else
    vmovdqu8 zmm0, [r8 + r12]
    vptestmb k1, zmm0, zmm0
    kmovq rax, k1
    mov ecx, 64
    tzcnt rdx, rax
    test rax, rax
    cmovz edx, ecx
%endif
    add r12d, edx
    cmp r12d, r14d
    jb .edge
    jmp .contour_end
.flagged:
    call sample_edge
    inc r12d
    cmp r12d, r14d
    jb .edge
.contour_end:
    call flush_medial
    mov eax, [T + TC.npath]
    cmp eax, [T + TC.save + 40]
    jne .contour
    cmp dword [T + TC.med_role], ROLE_OUTER
    jne .contour
    mov ecx, r13d
.check_dot:
    cmp byte [T + FLAG + rcx], 0
    je .contour
    inc ecx
    cmp ecx, r14d
    jb .check_dot
    call emit_dot
    jmp .contour
.done:
    ret

emit_dot:
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    mov ecx, r13d
    vpbroadcastd xmm0, [int_max]
    vpbroadcastd xmm1, [int_min]
    vxorpd xmm5, xmm5, xmm5
    LOADPT xmm4, r8, r9, rcx
.point:
    vmovd xmm2, [r8 + rcx * 4]
    vpinsrd xmm2, xmm2, [r9 + rcx * 4], 1
    vpminsd xmm0, xmm0, xmm2
    vpmaxsd xmm1, xmm1, xmm2
    LOADPT xmm6, r8, r9, rcx
    inc ecx
    LOADPT xmm7, r8, r9, rcx
    vsubpd xmm6, xmm6, xmm4
    vsubpd xmm7, xmm7, xmm4
    vshufpd xmm7, xmm7, xmm7, 1
    vmulpd xmm6, xmm6, xmm7
    vhsubpd xmm6, xmm6, xmm6
    vaddsd xmm5, xmm5, xmm6
    cmp ecx, r14d
    jb .point
    vmulsd xmm5, xmm5, [half]
    vucomisd xmm5, [dot_area]
    jb .done
    vpsubd xmm2, xmm1, xmm0
    vcvtdq2pd xmm2, xmm2
    vunpckhpd xmm3, xmm2, xmm2
    vmaxsd xmm6, xmm2, xmm3
    vminsd xmm7, xmm2, xmm3
    vucomisd xmm6, [dot_size]
    ja .done
    vmaxsd xmm7, xmm7, [dot_width]
    vdivsd xmm8, xmm5, xmm7
    vmaxsd xmm8, xmm8, [dot_length]
    vmulsd xmm8, xmm8, [half]
    vcvtsd2si edx, xmm8
    xor r10d, r10d
    vucomisd xmm2, xmm3
    setae r10b
    neg r10d
    mov r11d, r10d
    not r11d
    and r10d, edx
    and r11d, edx
    vpaddd xmm0, xmm0, xmm1
    vpsrad xmm0, xmm0, 1
    vmovd eax, xmm0
    vpextrd ecx, xmm0, 1
    vmulsd xmm7, xmm7, [per_unit]
    vcvtsd2ss xmm7, xmm7, xmm7
    mov esi, [T + TC.npoint]
    lea rdi, [T + PV_X]
    lea r8, [rax]
    sub eax, r10d
    mov [rdi + rsi * 4], eax
    lea eax, [r8 + r10]
    mov [rdi + rsi * 4 + 4], eax
    lea rdi, [T + PV_Y]
    mov eax, ecx
    sub eax, r11d
    mov [rdi + rsi * 4], eax
    lea eax, [rcx + r11]
    mov [rdi + rsi * 4 + 4], eax
    lea rdi, [T + PV_W]
    vmovss [rdi + rsi * 4], xmm7
    vmovss [rdi + rsi * 4 + 4], xmm7
    mov edx, 2
    mov ecx, ROLE_OUTER
    vxorps xmm0, xmm0, xmm0
    call add_path
.done:
    ret

add_path:
    mov eax, [T + TC.npath]
    mov byte [T + PA_SPLIT + rax], 0
    lea rdi, [T + PA_S]
    mov [rdi + rax * 4], esi
    lea rdi, [T + PA_C]
    mov [rdi + rax * 4], edx
    lea rdi, [T + PA_R]
    mov [rdi + rax * 4], ecx
    lea rdi, [T + PA_W]
    vmovss [rdi + rax * 4], xmm0
    inc eax
    mov [T + TC.npath], eax
    add esi, edx
    mov [T + TC.npoint], esi
    cmp eax, PATHS - 64
    ja too_complex
    cmp esi, POINTS - 262144
    ja too_complex
    ret

sample_edge:
    lea rax, [T + LEN]
    vmovsd xmm0, [rax + r12 * 8]
    vucomisd xmm0, [medial_step]
    ja .many
    vaddsd xmm1, xmm0, [T + TC.md_since]
    vmovsd [T + TC.md_since], xmm1
    vucomisd xmm1, [medial_space]
    jb .skip
    mov qword [T + TC.md_since], 0
    vmulsd xmm0, xmm0, [half]
    call ball
    test eax, eax
    jz .reject
    jmp push_medial
.reject:
    jmp flush_medial
.skip:
    ret
.many:
    mov rcx, [plus_inf_d]
    mov [T + TC.md_since], rcx
    lea rax, [T + DROP_LO]
    lea rcx, [T + DROP_HI]
    vcvtss2sd xmm1, xmm1, [rax + r12 * 4]
    vcvtss2sd xmm2, xmm2, [rcx + r12 * 4]
    vsubsd xmm1, xmm1, [drop_margin]
    vaddsd xmm2, xmm2, [drop_margin]
    vmovsd xmm4, [corner_inset]
    vsubsd xmm0, xmm0, xmm4
    vmaxsd xmm1, xmm1, xmm4
    vminsd xmm2, xmm2, xmm0
    vsubsd xmm2, xmm2, xmm1
    vucomisd xmm2, xmm4
    jbe .skip
    vmovsd [T + TC.sm_lo], xmm1
    vdivsd xmm1, xmm2, [medial_step]
    vroundsd xmm1, xmm1, xmm1, 10
    vcvttsd2si ebp, xmm1
    vdivsd xmm2, xmm2, xmm1
    vmovsd [T + TC.sm_step], xmm2
    mov [T + TC.sm_count], ebp
    mov dword [T + TC.sm_k], 0
    mov dword [T + TC.sm_try], 8
    xor eax, eax
    call .at
    mov [T + TC.sm_state], eax
    test eax, eax
    jnz .first_in
    call flush_medial
    jmp .chunk
.first_in:
    call push_medial
    vmovupd ymm0, [T + TC.cx]
    vmovupd [T + TC.sm_last], ymm0
.chunk:
    mov eax, [T + TC.sm_count]
    sub eax, [T + TC.sm_k]
    jle .skip
    mov ecx, [T + TC.sm_try]
    cmp eax, ecx
    cmova eax, ecx
    mov [T + TC.sm_left], eax
    cmp eax, 1
    je .fine
    cmp dword [T + TC.sm_state], 0
    je .fine
    cmp dword [T + TC.contact], 0
    jl .fine
    mov ecx, [T + TC.contact]
    mov [T + TC.sm_contact], ecx
    vmovupd ymm0, [T + TC.sm_last]
    vmovupd [T + TC.sm_from], ymm0
    add eax, [T + TC.sm_k]
    call .at
    vmovupd ymm0, [T + TC.sm_from]
    test eax, eax
    jz .uneven
    mov ecx, [T + TC.contact]
    cmp ecx, [T + TC.sm_contact]
    jne .uneven
    cmp dword [T + TC.md_dup], 0
    je .stretch
    vcvtsd2si eax, [T + TC.cx]
    vcvtsd2si ecx, [T + TC.cy]
    call near_scan
    jnc .reload
    call nearest_hit
    mov [T + TC.md_hit], edx
    mov eax, [T + TC.sm_left]
    add [T + TC.sm_k], eax
    jmp .stretched
.reload:
    vmovupd ymm0, [T + TC.sm_from]
.stretch:
    vmovupd ymm1, [T + TC.cx]
    vsubpd ymm1, ymm1, ymm0
    vcvtsi2sd xmm2, FP_SRC, dword [T + TC.sm_left]
    vbroadcastsd ymm2, xmm2
    vdivpd ymm1, ymm1, ymm2
    vmovupd [T + TC.sm_slope], ymm1
.even:
    vmovupd ymm0, [T + TC.sm_from]
    vaddpd ymm0, ymm0, [T + TC.sm_slope]
    vmovupd [T + TC.sm_from], ymm0
    vmovupd [T + TC.cx], ymm0
    call push_medial
    inc dword [T + TC.sm_k]
    dec dword [T + TC.sm_left]
    jnz .even
.stretched:
    mov ecx, [T + TC.sm_contact]
    mov [T + TC.contact], ecx
    vmovupd ymm0, [T + TC.cx]
    vmovupd [T + TC.sm_last], ymm0
    mov eax, [T + TC.sm_try]
    add eax, eax
    mov ecx, 8
    cmp eax, ecx
    cmova eax, ecx
    mov [T + TC.sm_try], eax
    jmp .chunk
.uneven:
    vmovupd [T + TC.sm_last], ymm0
    mov ecx, [T + TC.sm_contact]
    mov [T + TC.contact], ecx
    shr dword [T + TC.sm_left], 1
    mov eax, [T + TC.sm_left]
    mov [T + TC.sm_try], eax
    cmp eax, 1
    ja .chunk
.fine:
    mov eax, [T + TC.sm_k]
    inc eax
    mov [T + TC.sm_k], eax
    call .at
    mov ecx, [T + TC.sm_state]
    mov [T + TC.sm_state], eax
    test eax, eax
    jz .rejected
    test ecx, ecx
    jnz .take
    vmovupd ymm0, [T + TC.cx]
    vmovupd [T + TC.sm_best], ymm0
    vmovupd [T + TC.sm_from], ymm0
    mov eax, [T + TC.contact]
    mov [T + TC.sm_contact], eax
    mov eax, 1
    call bisect
    call push_medial
    vmovupd ymm0, [T + TC.sm_from]
    vmovupd [T + TC.cx], ymm0
    mov eax, [T + TC.sm_contact]
    mov [T + TC.contact], eax
.take:
    call push_medial
    vmovupd ymm0, [T + TC.cx]
    vmovupd [T + TC.sm_last], ymm0
    jmp .fine_next
.rejected:
    test ecx, ecx
    jz .drop
    vmovupd ymm0, [T + TC.sm_last]
    vmovupd [T + TC.sm_best], ymm0
    xor eax, eax
    call bisect
    call push_medial
.drop:
    call flush_medial
    mov dword [T + TC.contact], -1
.fine_next:
    dec dword [T + TC.sm_left]
    jnz .fine
    mov dword [T + TC.sm_try], 2
    cmp dword [T + TC.sm_state], 0
    jne .chunk
    mov dword [T + TC.sm_try], 8
    jmp .chunk
.at:
    vcvtsi2sd xmm0, FP_SRC, eax
    vmulsd xmm0, xmm0, [T + TC.sm_step]
    vaddsd xmm0, xmm0, [T + TC.sm_lo]
    vmovsd [T + TC.sm_t], xmm0
    jmp ball

bisect:
    vmovsd xmm1, [T + TC.sm_t]
    vsubsd xmm2, xmm1, [T + TC.sm_step]
    test eax, eax
    jz .set
    vmovapd xmm3, xmm1
    vmovapd xmm1, xmm2
    vmovapd xmm2, xmm3
.set:
    vmovsd [T + TC.sm_in], xmm2
    vmovsd [T + TC.sm_out], xmm1
    mov dword [T + TC.sm_steps], 3
.step:
    vmovsd xmm0, [T + TC.sm_in]
    vaddsd xmm0, xmm0, [T + TC.sm_out]
    vmulsd xmm0, xmm0, [half]
    vmovsd [T + TC.sm_mid], xmm0
    call ball
    vmovsd xmm0, [T + TC.sm_mid]
    test eax, eax
    jz .outside
    vmovsd [T + TC.sm_in], xmm0
    vmovupd ymm0, [T + TC.cx]
    vmovupd [T + TC.sm_best], ymm0
    jmp .next
.outside:
    vmovsd [T + TC.sm_out], xmm0
.next:
    dec dword [T + TC.sm_steps]
    jnz .step
    vmovupd ymm0, [T + TC.sm_best]
    vmovupd [T + TC.cx], ymm0
    ret

ball:
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    lea r10, [T + UX]
    lea r11, [T + UY]
    vmovsd xmm1, [r10 + r12 * 8]
    vmovsd xmm2, [r11 + r12 * 8]
    vcvtsi2sd xmm3, FP_SRC, dword [r8 + r12 * 4]
    vcvtsi2sd xmm4, FP_SRC, dword [r9 + r12 * 4]
    vfmadd231sd xmm3, xmm0, xmm1
    vfmadd231sd xmm4, xmm0, xmm2
    vxorpd xmm5, xmm2, [sign_both]
    vmovsd [T + TC.px], xmm3
    vmovsd [T + TC.py], xmm4
    vmovsd [T + TC.nx], xmm5
    vmovsd [T + TC.ny], xmm1
    vcvtsd2si eax, xmm3
    vcvtsd2si ecx, xmm4
%ifdef AVX2
%include "src-avx2/ball.inc"
%else
    vpbroadcastd zmm16, eax
    vpbroadcastd zmm17, ecx
    vcvtsd2ss xmm6, xmm5, xmm5
    vcvtsd2ss xmm7, xmm1, xmm1
    vbroadcastss zmm18, xmm6
    vbroadcastss zmm19, xmm7
    vmovsd xmm6, [T + TC.md_rmax]
    vcvtsd2ss xmm7, xmm6, xmm6
    vbroadcastss zmm20, xmm7
    vbroadcastss zmm21, [one_s]
    vbroadcastss zmm23, [half_s]
    vbroadcastss zmm24, [plus_inf]
    vpxord zmm25, zmm25, zmm25
    vfmadd231sd xmm3, xmm6, xmm5
    vfmadd231sd xmm4, xmm6, xmm1
    vcvtsd2si eax, xmm3
    vcvtsd2si ecx, xmm4
    vcvtsd2si edx, xmm6
    lea edi, [rax + rdx]
    sub eax, edx
    vpbroadcastd zmm26, eax
    vpbroadcastd zmm27, edi
    lea edi, [rcx + rdx]
    sub ecx, edx
    vpbroadcastd zmm28, ecx
    vpbroadcastd zmm29, edi
    vmovaps xmm22, xmm21
    lea rbx, [T + SRC_BLOCKS]
    lea r10, [T + FX]
    lea r11, [T + FY]
    lea rdi, [T + FL]
    xor ecx, ecx
.scan:
    vpcmpd k1, zmm27, [rbx + rcx * 4 + B_X0], GE
    vpcmpd k1{k1}, zmm26, [rbx + rcx * 4 + B_X1], LE
    vpcmpd k1{k1}, zmm29, [rbx + rcx * 4 + B_Y0], GE
    vpcmpd k1{k1}, zmm28, [rbx + rcx * 4 + B_Y1], LE
    kmovw eax, k1
    test eax, eax
    jz .scan_next
.block:
    tzcnt edx, eax
    blsr eax, eax
    add edx, ecx
    kmovw k7, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
    vpsubd zmm0, zmm16, [r8 + rdx * 4]
    vpsubd zmm1, zmm17, [r9 + rdx * 4]
    vcvtdq2ps zmm0, zmm0
    vcvtdq2ps zmm1, zmm1
    vmovups zmm2, [r10 + rdx * 4]
    vmovups zmm3, [r11 + rdx * 4]
    vmulps zmm4, zmm2, zmm1
    vfnmadd231ps zmm4, zmm3, zmm0
    vmulps zmm5, zmm19, zmm2
    vfnmadd231ps zmm5, zmm18, zmm3
    vsubps zmm6, zmm21, zmm5
    vdivps zmm6, zmm4, zmm6
    vmovaps zmm7, zmm0
    vfmadd231ps zmm7, zmm6, zmm18
    vmovaps zmm8, zmm1
    vfmadd231ps zmm8, zmm6, zmm19
    vmulps zmm7, zmm7, zmm2
    vfmadd231ps zmm7, zmm8, zmm3
    vcmpps k2{k7}, zmm4, zmm21, 14
    vcmpps k2{k2}, zmm5, zmm23, 1
    vcmpps k2{k2}, zmm7, zmm25, 13
    vcmpps k2{k2}, zmm7, [rdi + rdx * 4], 2
    vmulps zmm9, zmm0, zmm18
    vfmadd231ps zmm9, zmm1, zmm19
    vsubps zmm9, zmm25, zmm9
    vmulps zmm10, zmm0, zmm0
    vfmadd231ps zmm10, zmm1, zmm1
    vaddps zmm11, zmm9, zmm9
    vmulps zmm12, zmm11, zmm11
    vcmpps k3{k7}, zmm9, zmm21, 14
    vcmpps k3{k3}, zmm12, zmm10, 14
    vdivps zmm10, zmm10, zmm11
    vmovaps zmm12, zmm24
    vmovaps zmm12{k2}, zmm6
    vcmpps k3{k3}, zmm10, zmm12, 1
    vmovaps zmm12{k3}, zmm10
    vcmpps k4, zmm12, zmm20, 1
    kortestw k4, k4
    jz .block_next
    vextractf64x4 ymm14, zmm12, 1
    vminps ymm14, ymm14, ymm12
    vextractf128 xmm15, ymm14, 1
    vminps xmm14, xmm14, xmm15
    vpermilps xmm15, xmm14, 0x4E
    vminps xmm14, xmm14, xmm15
    vpermilps xmm15, xmm14, 0xB1
    vminss xmm14, xmm14, xmm15
    vbroadcastss zmm20, xmm14
    vcmpps k4, zmm12, zmm20, 0
    vdivps zmm9{k3}, zmm9, zmm20
    vsubps zmm5{k3}, zmm21, zmm9
    vcompressps zmm22{k4}, zmm5
    kmovw esi, k4
    tzcnt esi, esi
    kmovw r8d, k3
    bt r8d, esi
    lea esi, [rsi + rdx]
    mov r8d, -1
    cmovc esi, r8d
    mov [T + TC.contact], esi
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
.block_next:
    test eax, eax
    jnz .block
.scan_next:
    add ecx, 16
    cmp ecx, [T + TC.nblocks]
    jb .scan
    xor eax, eax
    vcvtss2sd xmm20, xmm20, xmm20
%endif
    vmovsd xmm3, [T + TC.md_rmax]
    vsubsd xmm3, xmm3, [one]
    vucomisd RADIUS, xmm3
    jae .no
    vucomiss CONTACT_COS, [minus_half_s]
    ja .no
    vaddsd xmm3, RADIUS, RADIUS
    vsubsd xmm0, xmm3, [T + TC.md_deduct]
    vucomisd xmm0, [T + TC.md_min]
    jb .no
    vmovsd [T + TC.r], xmm0
    vmovsd [T + TC.span], xmm3
    vmovsd xmm1, [T + TC.px]
    vmovsd xmm2, [T + TC.py]
    vfmadd231sd xmm1, RADIUS, [T + TC.nx]
    vfmadd231sd xmm2, RADIUS, [T + TC.ny]
    vmovsd [T + TC.cx], xmm1
    vmovsd [T + TC.cy], xmm2
    inc eax
    vucomisd RADIUS, [T + TC.md_tie]
    ja near_core
.no:
    ret

near_core:
    lea rbx, [T + RAW_BLOCKS]
    cmp dword [T + TC.nblocks_core], 0
    jne .ready
    push r12
    push r13
    push rbp
    mov eax, [T + TC.nblocks]
    push rax
    lea rsi, [T + TC.setE]
    call make_blocks
    pop rax
    mov ecx, [T + TC.nblocks]
    mov [T + TC.nblocks_core], ecx
    mov [T + TC.nblocks], eax
    pop rbp
    pop r13
    pop r12
.ready:
    lea r8, [T + E_X]
    lea r9, [T + E_Y]
%ifdef AVX2
%include "src-avx2/near.inc"
%else
    vbroadcastsd zmm16, [T + TC.cx]
    vbroadcastsd zmm17, [T + TC.cy]
    vcvtsd2si eax, [T + TC.cx]
    vcvtsd2si ecx, [T + TC.cy]
    vcvtsd2si edx, [tie_near]
    lea edi, [rax + rdx]
    sub eax, edx
    vpbroadcastd zmm26, eax
    vpbroadcastd zmm27, edi
    lea edi, [rcx + rdx]
    sub ecx, edx
    vpbroadcastd zmm28, ecx
    vpbroadcastd zmm29, edi
    vbroadcastsd zmm18, [tie_near]
    vmulpd zmm18, zmm18, zmm18
    vbroadcastsd zmm19, [one]
    vpxorq zmm20, zmm20, zmm20
    xor ecx, ecx
.scan:
    vpcmpd k1, zmm27, [rbx + rcx * 4 + B_X0], GE
    vpcmpd k1{k1}, zmm26, [rbx + rcx * 4 + B_X1], LE
    vpcmpd k1{k1}, zmm29, [rbx + rcx * 4 + B_Y0], GE
    vpcmpd k1{k1}, zmm28, [rbx + rcx * 4 + B_Y1], LE
    kmovw eax, k1
    test eax, eax
    jz .scan_next
.block:
    tzcnt edx, eax
    blsr eax, eax
    add edx, ecx
    mov edi, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
.half:
    kmovb k7, edi
    vcvtdq2pd zmm0, [r8 + rdx * 4]
    vcvtdq2pd zmm1, [r9 + rdx * 4]
    vcvtdq2pd zmm2, [r8 + rdx * 4 + 4]
    vcvtdq2pd zmm3, [r9 + rdx * 4 + 4]
    vsubpd zmm2, zmm2, zmm0
    vsubpd zmm3, zmm3, zmm1
    vsubpd zmm0, zmm16, zmm0
    vsubpd zmm1, zmm17, zmm1
    vmulpd zmm4, zmm0, zmm2
    vfmadd231pd zmm4, zmm1, zmm3
    vmulpd zmm5, zmm2, zmm2
    vfmadd231pd zmm5, zmm3, zmm3
    vdivpd zmm4, zmm4, zmm5
    vmaxpd zmm4, zmm4, zmm20
    vminpd zmm4, zmm4, zmm19
    vfnmadd231pd zmm0, zmm4, zmm2
    vfnmadd231pd zmm1, zmm4, zmm3
    vmulpd zmm0, zmm0, zmm0
    vfmadd231pd zmm0, zmm1, zmm1
    vcmppd k2{k7}, zmm0, zmm18, 1
    kortestb k2, k2
    jnz .touching
    add edx, 8
    shr edi, 8
    jnz .half
    test eax, eax
    jnz .block
.scan_next:
    add ecx, 16
%endif
    cmp ecx, [T + TC.nblocks_core]
    jb .scan
    mov eax, 1
    ret
.touching:
    xor eax, eax
    ret

near_scan:
    vmovsd xmm0, [T + TC.span]
    vmulsd xmm0, xmm0, [medial_near]
    vmaxsd xmm0, xmm0, [medial_reach]
    vmulsd xmm0, xmm0, xmm0
    vcvtsd2ss xmm0, xmm0, xmm0
%ifdef AVX2
%include "src-avx2/samples.inc"
%else
    vbroadcastss zmm0, xmm0
    vpbroadcastd zmm1, eax
    vpbroadcastd zmm2, ecx
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
    xor edx, edx
    mov r8d, [T + TC.nmed]
    lea r9d, [r8 - 5]
    mov r10d, [T + TC.med_start]
    cmp r9d, r10d
    cmovl r9d, r10d
.near:
    mov r10d, r9d
    sub r10d, edx
    jle .clear
    mov r11d, 16
    cmp r10d, r11d
    cmova r10d, r11d
    mov r11d, 0xFFFF
    bzhi r11d, r11d, r10d
    kmovw k1, r11d
    vpsubd zmm3, zmm1, [rsi + rdx * 4]
    vpsubd zmm4, zmm2, [rdi + rdx * 4]
    vcvtdq2ps zmm3, zmm3
    vcvtdq2ps zmm4, zmm4
    vmulps zmm3, zmm3, zmm3
    vfmadd231ps zmm3, zmm4, zmm4
    vcmpps k2{k1}, zmm3, zmm0, 1
    kortestw k2, k2
    jnz .hit
%endif
    add edx, 16
    jmp .near
.clear:
    clc
    ret
.hit:
    stc
    ret

push_medial:
    mov dword [T + TC.md_dup], 0
    vcvtsd2si eax, [T + TC.cx]
    vcvtsd2si ecx, [T + TC.cy]
    mov edx, [T + TC.nmed]
    cmp edx, [T + TC.med_start]
    je .fresh
    vmovsd xmm1, [T + TC.cx]
    vmovsd xmm2, [T + TC.cy]
    vsubsd xmm1, xmm1, [T + TC.md_lastx]
    vsubsd xmm2, xmm2, [T + TC.md_lasty]
    vmulsd xmm1, xmm1, xmm1
    vfmadd231sd xmm1, xmm2, xmm2
    vucomisd xmm1, [medial_tiny2]
    jb .skip
    vucomisd xmm1, [medial_jump2]
    jb .fresh
    push rax
    push rcx
    call flush_medial
    pop rcx
    pop rax
.fresh:
    call near_scan
    jc .duplicate
.alone:
    mov edx, [T + TC.nmed]
    cmp edx, [T + TC.med_start]
    jne .append
    mov edx, [T + TC.md_hit]
    mov dword [T + TC.md_hit], -1
    test edx, edx
    js .append
    vmovd xmm3, eax
    vpinsrd xmm3, xmm3, ecx, 1
    vmovd xmm4, [rsi + rdx * 4]
    vpinsrd xmm4, xmm4, [rdi + rdx * 4], 1
    vpsubd xmm3, xmm3, xmm4
    vcvtdq2pd xmm3, xmm3
    vmulpd xmm3, xmm3, xmm3
    vhaddpd xmm3, xmm3, xmm3
    vucomisd xmm3, [medial_join2]
    ja .append
    push rax
    push rcx
    call copy_sample
    pop rcx
    pop rax
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
.append:
    mov edx, [T + TC.nmed]
    mov [rsi + rdx * 4], eax
    mov [rdi + rdx * 4], ecx
    vmovsd xmm3, [T + TC.r]
    vmulsd xmm3, xmm3, [per_unit]
    cmp dword [T + TC.med_role], ROLE_OUTER
    je .thin
    vaddsd xmm3, xmm3, [cap_loss]
    vmaxsd xmm3, xmm3, [gap_width]
    jmp .width
.thin:
    vmaxsd xmm3, xmm3, [thin_width]
.width:
    vcvtsd2ss xmm3, xmm3, xmm3
    lea rsi, [T + MD_W]
    vmovss [rsi + rdx * 4], xmm3
    inc edx
    mov [T + TC.nmed], edx
    cmp edx, POINTS - 64
    ja too_complex
    vmovsd xmm1, [T + TC.cx]
    vmovsd [T + TC.md_lastx], xmm1
    vmovsd xmm1, [T + TC.cy]
    vmovsd [T + TC.md_lasty], xmm1
.skip:
    ret
.duplicate:
    call nearest_hit
    push rdx
    mov ecx, [T + TC.nmed]
    cmp ecx, [T + TC.med_start]
    je .joined
    call copy_sample
.joined:
    call flush_medial
    pop rdx
    mov [T + TC.md_hit], edx
    mov dword [T + TC.md_dup], 1
    ret

nearest_hit:
%ifdef AVX2
%include "src-avx2/nearest.inc"
%else
    vbroadcastss zmm4, [plus_inf]
    vmovaps zmm4{k2}, zmm3
    vextractf64x4 ymm5, zmm4, 1
    vminps ymm5, ymm5, ymm4
    vextractf128 xmm6, ymm5, 1
    vminps xmm5, xmm5, xmm6
    vpermilps xmm6, xmm5, 0x4E
    vminps xmm5, xmm5, xmm6
    vpermilps xmm6, xmm5, 0xB1
    vminss xmm5, xmm5, xmm6
    vbroadcastss zmm5, xmm5
    vcmpps k1{k2}, zmm4, zmm5, 0
    kmovw eax, k1
%endif
    tzcnt eax, eax
    add edx, eax
    ret

copy_sample:
    mov ecx, [T + TC.nmed]
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
    mov eax, [rsi + rdx * 4]
    mov [rsi + rcx * 4], eax
    mov eax, [rdi + rdx * 4]
    mov [rdi + rcx * 4], eax
    lea rsi, [T + MD_W]
    mov eax, [rsi + rdx * 4]
    mov [rsi + rcx * 4], eax
    inc ecx
    mov [T + TC.nmed], ecx
    ret

flush_medial:
    mov dword [T + TC.md_hit], -1
    mov eax, [T + TC.med_start]
    mov ecx, [T + TC.nmed]
    mov [T + TC.med_start], ecx
    sub ecx, eax
    cmp ecx, 2
    jge .long
    ret
.long:
    add ecx, eax
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
    lea r8, [T + MD_W]
    mov edx, [T + TC.npoint]
    lea r9, [T + PV_X]
    lea r10, [T + PV_Y]
    lea r11, [T + PV_W]
    vxorpd xmm9, xmm9, xmm9
%macro COPY_MEDIAL 0
    mov ebx, [rsi + rax * 4]
    mov [r9 + rdx * 4], ebx
    mov ebx, [rdi + rax * 4]
    mov [r10 + rdx * 4], ebx
    mov ebx, [r8 + rax * 4]
    mov [r11 + rdx * 4], ebx
    inc edx
%endmacro
    COPY_MEDIAL
    LOADPT xmm0, rsi, rdi, rax
    vmovss xmm1, [r8 + rax * 4]
.point:
    inc eax
    lea ebx, [rax + 1]
    cmp ebx, ecx
    jae .last
    LOADPT xmm2, rsi, rdi, rax
    LOADPT xmm3, rsi, rdi, rbx
    vsubpd xmm2, xmm2, xmm0
    vsubpd xmm3, xmm3, xmm0
    vshufpd xmm4, xmm3, xmm3, 1
    vmulpd xmm4, xmm4, xmm2
    vhsubpd xmm4, xmm4, xmm4
    vmulsd xmm4, xmm4, xmm4
    vmulpd xmm5, xmm3, xmm3
    vhaddpd xmm5, xmm5, xmm5
    vmulsd xmm5, xmm5, [medial_flat2]
    vucomisd xmm4, xmm5
    ja .keep
    vmovss xmm6, [r8 + rax * 4]
    vsubss xmm6, xmm6, xmm1
    vandps xmm6, xmm6, [abs_mask_s]
    vucomiss xmm6, [width_step]
    ja .keep
    vmovss xmm6, [r8 + rbx * 4]
    vsubss xmm6, xmm6, xmm1
    vandps xmm6, xmm6, [abs_mask_s]
    vucomiss xmm6, [width_step]
    jbe .point
.keep:
    COPY_MEDIAL
    LOADPT xmm7, rsi, rdi, rax
    vsubpd xmm8, xmm7, xmm0
    vmulpd xmm8, xmm8, xmm8
    vhaddpd xmm8, xmm8, xmm8
    vsqrtsd xmm8, xmm8, xmm8
    vaddsd xmm9, xmm9, xmm8
    vmovapd xmm0, xmm7
    vmovss xmm1, [r8 + rax * 4]
    jmp .point
.last:
    COPY_MEDIAL
    LOADPT xmm7, rsi, rdi, rax
    vsubpd xmm8, xmm7, xmm0
    vmulpd xmm8, xmm8, xmm8
    vhaddpd xmm8, xmm8, xmm8
    vsqrtsd xmm8, xmm8, xmm8
    vaddsd xmm9, xmm9, xmm8
    cmp dword [T + TC.med_role], ROLE_GAP
    jne .thin
    vucomisd xmm9, [units]
    jb .drop
.thin:
    vucomisd xmm9, [medial_least]
    jb .drop
    mov esi, [T + TC.npoint]
    sub edx, esi
    mov ecx, [T + TC.med_role]
    vxorps xmm0, xmm0, xmm0
    jmp add_path
.drop:
    ret
