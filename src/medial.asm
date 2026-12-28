trim_insets:
    mov r12, [T + TC.src]
    mov r8, [r12 + SET.x]
    mov r9, [r12 + SET.y]
    mov r10, [r12 + SET.cs]
    mov r11, [r12 + SET.cn]
    vmovsd xmm6, [T + TC.md_max]
    vaddsd xmm6, xmm6, [core_eps]
    vxorpd xmm7, xmm7, xmm7
    vsubsd xmm7, xmm7, [core_eps]
    xor ebx, ebx
    xor ebp, ebp
.loop:
    mov esi, [r10 + rbx * 4]
    mov ecx, [r11 + rbx * 4]
    lea edi, [rsi + rcx]
    mov eax, esi
    cmp ecx, 8
    ja .edge
    vmovsd xmm0, [T + LEN + rsi * 8]
    lea ecx, [rsi + 1]
.longest:
    vucomisd xmm0, [T + LEN + rcx * 8]
    cmovb eax, ecx
    vmaxsd xmm0, xmm0, [T + LEN + rcx * 8]
    inc ecx
    cmp ecx, edi
    jb .longest
.edge:
    mov r13d, [r8 + rax * 4]
    mov r14d, [r9 + rax * 4]
    vmovsd xmm0, [T + UX + rax * 8]
    vmovsd xmm1, [T + UY + rax * 8]
    lea ecx, [rsi + rdi]
    shr ecx, 1
    mov edx, esi
.project:
    mov eax, [r8 + rcx * 4]
    sub eax, r13d
    vcvtsi2sd xmm2, FP_SRC, eax
    mov eax, [r9 + rcx * 4]
    sub eax, r14d
    vcvtsi2sd xmm3, FP_SRC, eax
    vmulsd xmm2, xmm2, xmm1
    vfmsub231sd xmm2, xmm3, xmm0
    vucomisd xmm2, xmm6
    ja .keep
    vucomisd xmm2, xmm7
    jb .keep
    mov ecx, edx
    inc edx
    cmp ecx, edi
    jb .project
    mov r13d, [T + RAW_CS + rbx * 4]
    mov ecx, [T + RAW_CN + rbx * 4]
    lea r14d, [r13 + rcx]
    mov eax, r13d
    vxorpd xmm0, xmm0, xmm0
    vmovsd xmm1, [one]
    call mark_range
    mov r8, [r12 + SET.x]
    mov r9, [r12 + SET.y]
    mov r10, [r12 + SET.cs]
    mov r11, [r12 + SET.cn]
    jmp .next
.keep:
    cmp ebp, ebx
    je .kept
    mov eax, [T + RAW_CS + rbx * 4]
    mov ecx, [T + RAW_CN + rbx * 4]
    mov [T + RAW_CS + rbp * 4], eax
    mov [T + RAW_CN + rbp * 4], ecx
.kept:
    inc ebp
.next:
    inc ebx
    cmp ebx, [r12 + SET.nc]
    jb .loop
    mov [T + TC.setRaw + SET.nc], ebp
    ret
%define PROBE_MOST 12
%define PROBE_K (SCRATCH + 2048)
%define PROBE_EDGE (SCRATCH + 2112)
%define PROBE_SPLIT (SCRATCH + 2624)
%define PROBE_COS 64
%define PROBE_HIT 128
%define PROBE_X 192
%define PROBE_Y 320
%ifdef AVX2
%include "src-avx2/probe.inc"
%else
%macro PROBE_FIND 0
    vpbroadcastd zmm0, eax
    vpcmpeqd k1, zmm0, [T + PROBE_K]
    kmovw ecx, k1
    test ecx, ecx
%endmacro
%define PROBE_LANES 16
%define PROBE_NEXT 9
%macro PROBE_JUDGE 0
    vmovsd xmm2, [T + TC.md_rmax]
    vsubsd xmm2, xmm2, [one]
    vextractf64x4 ymm1, zmm20, 1
    vbroadcastsd zmm2, xmm2
    vcvtps2pd zmm0, ymm20
    vcvtps2pd zmm1, ymm1
    vcmppd k1, zmm0, zmm2, 1
    vcmppd k2, zmm1, zmm2, 1
    vaddpd zmm0, zmm0, zmm0
    vaddpd zmm1, zmm1, zmm1
    vsubpd zmm0, zmm0, [T + TC.md_deduct]{1to8}
    vsubpd zmm1, zmm1, [T + TC.md_deduct]{1to8}
    vcmppd k1{k1}, zmm0, [T + TC.md_min]{1to8}, 13
    vcmppd k2{k2}, zmm1, [T + TC.md_min]{1to8}, 13
    kunpckbw k1, k2, k1
    vcmpps k1{k1}, zmm22, [minus_half_s]{1to16}, 2
    kmovw ecx, k1
%endmacro
%macro PROBE_SPREAD 1
    vpbroadcastd zmm2, ecx
    vpaddd zmm2, zmm2, [%1]
    vmovdqa32 [T + PROBE_K], zmm2
    vextracti64x4 ymm3, zmm2, 1
    vcvtdq2pd zmm0, ymm2
    vcvtdq2pd zmm1, ymm3
    vmulpd zmm0, zmm0, [T + TC.sm_step]{1to8}
    vmulpd zmm1, zmm1, [T + TC.sm_step]{1to8}
    vaddpd zmm0, zmm0, [T + TC.sm_lo]{1to8}
    vaddpd zmm1, zmm1, [T + TC.sm_lo]{1to8}
%endmacro
%macro PROBE_POINTS 0
    vbroadcastsd zmm6, xmm2
    vbroadcastsd zmm8, xmm3
    vbroadcastsd zmm10, xmm4
    vbroadcastsd zmm11, xmm5
    vmovapd zmm7, zmm6
    vmovapd zmm9, zmm8
    vfmadd231pd zmm6, zmm0, zmm10
    vfmadd231pd zmm7, zmm1, zmm10
    vfmadd231pd zmm8, zmm0, zmm11
    vfmadd231pd zmm9, zmm1, zmm11
    vmovupd [rdi + PROBE_X], zmm6
    vmovupd [rdi + PROBE_X + 64], zmm7
    vmovupd [rdi + PROBE_Y], zmm8
    vmovupd [rdi + PROBE_Y + 64], zmm9
    vcvtpd2dq ymm6, zmm6
    vcvtpd2dq ymm7, zmm7
    vcvtpd2dq ymm8, zmm8
    vcvtpd2dq ymm9, zmm9
    vinserti64x4 zmm16, zmm6, ymm7, 1
    vinserti64x4 zmm17, zmm8, ymm9, 1
    vcvtsd2ss xmm12, xmm12, xmm12
    vcvtsd2ss xmm4, xmm4, xmm4
    vbroadcastss zmm18, xmm12
    vbroadcastss zmm19, xmm4
    vcvtsd2ss xmm12, xmm12, [T + TC.md_rmax]
    vbroadcastss zmm20, xmm12
    vbroadcastss zmm21, [one_s]
    vmovaps zmm22, zmm21
    vbroadcastss zmm23, [half_s]
    vbroadcastss zmm24, [plus_inf]
    vpxord zmm25, zmm25, zmm25
    vpternlogd zmm26, zmm26, zmm26, 0xFF
%endmacro
%macro PROBE_SEGMENT 0
    vpsubd zmm0, zmm16, [T + NEAR_X + rdx * 4]{1to16}
    vpsubd zmm1, zmm17, [T + NEAR_Y + rdx * 4]{1to16}
    vcvtdq2ps zmm0, zmm0
    vcvtdq2ps zmm1, zmm1
    vbroadcastss zmm2, [T + NEAR_FX + rdx * 4]
    vbroadcastss zmm3, [T + NEAR_FY + rdx * 4]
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
    vcmpps k2, zmm4, zmm21, 14
    vcmpps k2{k2}, zmm5, zmm23, 1
    vcmpps k2{k2}, zmm7, zmm25, 13
    vcmpps k2{k2}, zmm7, [T + NEAR_FL + rdx * 4]{1to16}, 2
    vmulps zmm9, zmm0, zmm18
    vfmadd231ps zmm9, zmm1, zmm19
    vsubps zmm9, zmm25, zmm9
    vmulps zmm10, zmm0, zmm0
    vfmadd231ps zmm10, zmm1, zmm1
    vaddps zmm11, zmm9, zmm9
    vmulps zmm12, zmm11, zmm11
    vcmpps k3, zmm9, zmm21, 14
    vcmpps k3{k3}, zmm12, zmm10, 14
    vdivps zmm10, zmm10, zmm11
    vmovaps zmm12, zmm24
    vmovaps zmm12{k2}, zmm6
    vcmpps k3{k3}, zmm10, zmm12, 1
    vmovaps zmm12{k3}, zmm10
    vcmpps k4, zmm12, zmm20, 1
    vdivps zmm9{k3}, zmm9, zmm12
    vsubps zmm5{k3}, zmm21, zmm9
    vmovaps zmm20{k4}, zmm12
    vmovaps zmm22{k4}, zmm5
    vpbroadcastd zmm8, [T + NEAR_ID + rdx * 4]
    vpternlogd zmm8{k3}, zmm8, zmm8, 0xFF
    vmovdqa32 zmm26{k4}, zmm8
%endmacro
%macro PROBE_STORE 0
    vmovups [rdi], zmm20
    vmovups [rdi + PROBE_COS], zmm22
    vmovdqu32 [rdi + PROBE_HIT], zmm26
%endmacro
%endif

medial:
    cmp dword [T + TC.dropped], 0
    jne .work
    ret
.work:
    mov rsi, [T + TC.src]
    lea rbx, [T + SRC_BLOCKS]
    call make_blocks
    mov ecx, [T + TC.nblocks]
    lea rdi, [T + SRC_GROUPS]
    call make_groups
    mov [T + TC.src_groups], eax
    mov dword [T + TC.mgrid_on], 0
    mov dword [T + TC.md_clear], 0
    mov dword [T + TC.nmed], 0
    mov dword [T + TC.med_start], 0
    mov dword [T + TC.md_hit], -1
    vmovsd xmm0, [T + TC.md_max]
    vmulsd xmm0, xmm0, [half]
    vsubsd xmm1, xmm0, [tie_reach]
    vaddsd xmm0, xmm0, [tie_reach]
    vmovsd [T + TC.md_rmax], xmm0
    cmp dword [T + TC.med_role], ROLE_GAP
    jne .tie
    vmovsd xmm1, [T + TC.save + 128]
.tie:
    vmovsd [T + TC.md_tie], xmm1
    mov dword [T + TC.nblocks_core], 0
    mov dword [T + TC.reach_end], 0
    vmulsd xmm0, xmm0, [reach_grow]
    vaddsd xmm0, xmm0, [reach_slack]
    vcvtsd2si eax, xmm0
    mov [T + TC.reach_margin], eax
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
    cmp dword [T + TC.med_role], ROLE_OUTER
    jne .sample
    mov ecx, r13d
.check_dot:
    cmp byte [T + FLAG + rcx], 0
    je .sample
    inc ecx
    cmp ecx, r14d
    jb .check_dot
    call emit_dot
    jc .contour
.sample:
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
    vmovsd xmm8, [cap_loss]
    cmp dword [T + TC.layer], 0
    jne .density
    vmovsd xmm8, [first_loss]
.density:
    vmulsd xmm8, xmm8, [units]
    vsubsd xmm8, xmm7, xmm8
    vdivsd xmm8, xmm5, xmm8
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
    stc
    ret
.done:
    clc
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
.clear_edge:
    mov dword [T + TC.contact], -1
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
    vmovsd [T + TC.sm_span], xmm2
    call sweep
    cmp dword [T + TC.nnear], 0
    je .clear_edge
    vmovsd xmm2, [T + TC.sm_span]
    vdivsd xmm1, xmm2, [medial_step]
    vroundsd xmm1, xmm1, xmm1, 10
    vcvttsd2si ebp, xmm1
    vdivsd xmm2, xmm2, xmm1
    vmovsd [T + TC.sm_step], xmm2
    mov [T + TC.sm_count], ebp
    mov dword [T + TC.sm_k], 0
    mov dword [T + TC.sm_try], 8
    xor eax, eax
    cmp dword [T + TC.near_full], 0
    jne .unprobed
    cmp dword [T + TC.nnear], PROBE_MOST
    setbe al
.unprobed:
    mov [T + TC.probing], eax
    vpcmpeqd ymm0, ymm0, ymm0
    vmovdqa [T + PROBE_K], ymm0
    vmovdqa [T + PROBE_K + 32], ymm0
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
    call clear_ahead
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
    mov dword [T + TC.md_clear], 0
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
    mov eax, [T + TC.sm_state]
    xor eax, 1
    and eax, [T + TC.probing]
    jz .step
.outside:
    mov eax, [T + TC.sm_k]
    mov r8d, [T + TC.probe_run]
    lea ecx, [rax + 1]
    sub ecx, [T + PROBE_K]
    cmp ecx, r8d
    jae .look
    mov edx, [T + TC.probe_in]
    shrx edx, edx, ecx
    sub r8d, ecx
    bts edx, r8d
    tzcnt edx, edx
    mov ecx, [T + TC.sm_count]
    sub ecx, eax
    cmp edx, ecx
    cmova edx, ecx
    test edx, edx
    jz .step
    mov dword [T + TC.contact], -1
    add eax, edx
    sub ecx, edx
    mov [T + TC.sm_k], eax
    jz .skip
    sub edx, [T + TC.sm_left]
    js .passed
    and edx, 7
    neg edx
    add edx, 8
    cmp edx, ecx
    cmova edx, ecx
    mov dword [T + TC.sm_try], 8
    neg edx
.passed:
    neg edx
    mov [T + TC.sm_left], edx
    jmp .outside
.look:
    lea ecx, [rax + 1]
    PROBE_SPREAD iota
    lea rdi, [T + PROBE_EDGE]
    call probe
    PROBE_JUDGE
    mov [T + TC.probe_in], ecx
    mov dword [T + TC.probe_run], PROBE_LANES
    jmp .outside
.step:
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
    cmp dword [T + TC.probing], 0
    je .alone
    PROBE_FIND
    jz .fresh
    tzcnt ecx, ecx
    lea rdi, [T + PROBE_EDGE]
    jmp take_probe
.fresh:
    push rax
    mov ecx, [T + TC.sm_k]
    PROBE_SPREAD probe_steps
    lea rdi, [T + PROBE_EDGE]
    call probe
    PROBE_JUDGE
    mov [T + TC.probe_in], ecx
    mov dword [T + TC.probe_run], PROBE_NEXT
    pop rax
    jmp .at
.alone:
    vcvtsi2sd xmm0, FP_SRC, eax
    vmulsd xmm0, xmm0, [T + TC.sm_step]
    vaddsd xmm0, xmm0, [T + TC.sm_lo]
    vmovsd [T + TC.sm_t], xmm0
    jmp ball_near

bisect:
    cmp dword [T + TC.probing], 0
    jne split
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
    call ball_near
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

split:
    vcvtsi2sd xmm1, xmm1, dword [T + TC.sm_k]
    vmulsd xmm1, xmm1, [T + TC.sm_step]
    vaddsd xmm1, xmm1, [T + TC.sm_lo]
    vsubsd xmm2, xmm1, [T + TC.sm_step]
    test eax, eax
    jz .set
    vmovapd xmm3, xmm1
    vmovapd xmm1, xmm2
    vmovapd xmm2, xmm3
.set:
    vmovddup xmm7, [half]
    vaddsd xmm3, xmm2, xmm1
    vmulsd xmm3, xmm3, xmm7
    vunpcklpd xmm4, xmm2, xmm3
    vunpcklpd xmm5, xmm3, xmm1
    vaddpd xmm4, xmm4, xmm5
    vmulpd xmm4, xmm4, xmm7
    vunpcklpd xmm0, xmm2, xmm4
    vblendpd xmm6, xmm5, xmm4, 2
    vinsertf128 ymm0, ymm0, xmm6, 1
    vunpcklpd xmm6, xmm4, xmm3
    vunpckhpd xmm5, xmm4, xmm5
    vinsertf128 ymm6, ymm6, xmm5, 1
    vaddpd ymm0, ymm0, ymm6
    vbroadcastsd ymm7, xmm7
    vmulpd ymm0, ymm0, ymm7
    vmovddup xmm3, xmm3
    vinsertf128 ymm1, ymm3, xmm4, 1
%ifndef AVX2
    vinsertf64x4 zmm0, zmm0, ymm1, 1
    vmovapd zmm1, zmm0
%endif
    lea rdi, [T + PROBE_SPLIT]
    call probe
    mov dword [T + TC.sm_node], 0
    mov dword [T + TC.sm_steps], 3
.walk:
    mov ecx, [T + TC.sm_node]
    lea rdi, [split_lanes]
    movzx ecx, byte [rdi + rcx]
    lea rdi, [T + PROBE_SPLIT]
    call take_probe
    mov ecx, [T + TC.sm_node]
    lea ecx, [rcx * 2 + 1]
    test eax, eax
    jz .outer
    vmovupd ymm0, [T + TC.cx]
    vmovupd [T + TC.sm_best], ymm0
    inc ecx
.outer:
    mov [T + TC.sm_node], ecx
    dec dword [T + TC.sm_steps]
    jnz .walk
    vmovupd ymm0, [T + TC.sm_best]
    vmovupd [T + TC.cx], ymm0
    ret

take_probe:
    vmovss RADIUS, [rdi + rcx * 4]
    vmovss CONTACT_COS, [rdi + rcx * 4 + PROBE_COS]
    mov eax, [rdi + rcx * 4 + PROBE_HIT]
    mov [T + TC.contact], eax
    vmovsd xmm1, [rdi + rcx * 8 + PROBE_X]
    vmovsd xmm2, [rdi + rcx * 8 + PROBE_Y]
    vmovsd [T + TC.px], xmm1
    vmovsd [T + TC.py], xmm2
    jmp ball.ball_end

probe:
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    vxorpd xmm2, xmm2, xmm2
    vcvtsi2sd xmm3, xmm2, dword [r9 + r12 * 4]
    vcvtsi2sd xmm2, xmm2, dword [r8 + r12 * 4]
    vmovsd xmm4, [T + UX + r12 * 8]
    vmovsd xmm5, [T + UY + r12 * 8]
    vxorpd xmm12, xmm5, [sign_both]
    vmovsd [T + TC.nx], xmm12
    vmovsd [T + TC.ny], xmm4
    mov ecx, [T + TC.nnear]
    xor edx, edx
    PROBE_POINTS
.segment:
    PROBE_SEGMENT
    inc edx
    cmp edx, ecx
    jb .segment
    PROBE_STORE
    ret

%ifdef AVX2
%include "src-avx2/ball.inc"
%else
%macro BALL_SETUP 0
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
    vmovaps xmm22, xmm21
%endmacro
%macro BALL_BOX 0
    vfmadd231sd xmm3, xmm6, xmm5
    vfmadd231sd xmm4, xmm6, xmm1
    vcvtsd2si eax, xmm3
    vcvtsd2si ecx, xmm4
    vcvtsd2si edx, xmm6
    lea edi, [rax + rdx]
    sub eax, edx
    mov [T + SCRATCH + 160], eax
    mov [T + SCRATCH + 164], edi
    vpbroadcastd zmm26, eax
    vpbroadcastd zmm27, edi
    lea edi, [rcx + rdx]
    sub ecx, edx
    mov [T + SCRATCH + 168], ecx
    mov [T + SCRATCH + 172], edi
    vpbroadcastd zmm28, ecx
    vpbroadcastd zmm29, edi
%endmacro
%macro TRY_BLOCK 1
%if %1
    mov eax, [T + TC.nnear]
    sub eax, edx
    mov esi, 16
    cmp eax, esi
    cmova eax, esi
    mov esi, 0xFFFF
    bzhi esi, esi, eax
    kmovw k7, esi
%else
    kmovw k7, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
%endif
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
    jz %%next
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
%if %1
    mov esi, [T + NEAR_ID + rsi * 4]
%endif
    mov r8d, -1
    cmovc esi, r8d
    mov [T + TC.contact], esi
%if %1
    lea r8, [T + NEAR_X]
%else
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
%endif
%%next:
%endmacro
%macro SWEEP_CONSTANTS 0
    vpbroadcastd zmm16, eax
    vpbroadcastd zmm17, ecx
    vbroadcastss zmm18, [r10 + r12 * 4]
    vbroadcastss zmm19, [r11 + r12 * 4]
    vbroadcastss zmm20, [T + SCRATCH + 200]
    vbroadcastss zmm21, [T + SCRATCH + 204]
    vbroadcastss zmm22, [T + SCRATCH + 208]
    vbroadcastss zmm23, [half_s]
    vbroadcastss zmm24, [one_s]
    vpxord zmm25, zmm25, zmm25
    vsubps zmm26, zmm20, zmm22
    vaddps zmm27, zmm21, zmm22
    vaddps zmm28, zmm22, zmm22
    vsubps zmm29, zmm21, zmm20
%endmacro
%macro SWEEP_BLOCK 0
    kmovw k7, [rbx + rdx * 4 + B_MASK]
    mov eax, edx
    shl eax, 4
    vmovdqu32 zmm0, [r8 + rax * 4]
    vmovdqu32 zmm1, [r9 + rax * 4]
    vpsubd zmm0, zmm0, zmm16
    vpsubd zmm1, zmm1, zmm17
    vcvtdq2ps zmm0, zmm0
    vcvtdq2ps zmm1, zmm1
    vmovups zmm2, [r10 + rax * 4]
    vmovups zmm3, [r11 + rax * 4]
    vmulps zmm4, zmm0, zmm18
    vfmadd231ps zmm4, zmm1, zmm19
    vmulps zmm5, zmm1, zmm18
    vfnmadd231ps zmm5, zmm0, zmm19
    vmulps zmm6, zmm2, zmm18
    vfmadd231ps zmm6, zmm3, zmm19
    vmulps zmm7, zmm3, zmm18
    vfnmadd231ps zmm7, zmm2, zmm19
    vmovaps zmm8, zmm4
    vfmadd231ps zmm8, zmm6, [rdi + rax * 4]
    vmovaps zmm9, zmm5
    vfmadd231ps zmm9, zmm7, [rdi + rax * 4]
    vsubps zmm10, zmm4, zmm20
    vmulps zmm11, zmm7, zmm10
    vfnmadd231ps zmm11, zmm6, zmm5
    vmovaps zmm12, zmm11
    vfnmadd231ps zmm12, zmm7, zmm29
    vmaxps zmm13, zmm11, zmm12
    vminps zmm11, zmm11, zmm12
    vsubps zmm12, zmm24, zmm6
    vmulps zmm12, zmm12, zmm22
    vcmpps k2{k7}, zmm6, zmm23, 1
    vcmpps k2{k2}, zmm13, zmm25, 14
    vcmpps k2{k2}, zmm11, zmm12, 1
    vmaxps zmm13, zmm5, zmm9
    vminps zmm9, zmm5, zmm9
    vcmpps k2{k2}, zmm13, zmm25, 14
    vcmpps k2{k2}, zmm9, zmm28, 1
    vmaxps zmm13, zmm4, zmm8
    vminps zmm8, zmm4, zmm8
    vcmpps k2{k2}, zmm13, zmm26, 14
    vcmpps k2{k2}, zmm8, zmm27, 1
    vsubps zmm10, zmm20, zmm4
    vsubps zmm11, zmm4, zmm21
    vmaxps zmm10, zmm10, zmm11
    vmaxps zmm10, zmm10, zmm25
    vmulps zmm10, zmm10, zmm10
    vfmadd231ps zmm10, zmm5, zmm5
    vmulps zmm11, zmm5, zmm28
    vcmpps k3{k7}, zmm5, zmm23, 14
    vcmpps k3{k3}, zmm10, zmm11, 1
    korw k1, k2, k3
    kortestw k1, k1
    jz %%none
    mov esi, [T + TC.nnear]
    cmp esi, NEAR_MAX - 16
    ja %%full
    vpbroadcastd zmm4, eax
    vpaddd zmm4, zmm4, [iota]
    vmovdqu32 zmm0, [r8 + rax * 4]
    vmovdqu32 zmm1, [r9 + rax * 4]
    vmovups zmm5, [rdi + rax * 4]
    vpcompressd zmm0{k1}{z}, zmm0
    vpcompressd zmm1{k1}{z}, zmm1
    vcompressps zmm2{k1}{z}, zmm2
    vcompressps zmm3{k1}{z}, zmm3
    vcompressps zmm5{k1}{z}, zmm5
    vpcompressd zmm4{k1}{z}, zmm4
    vmovdqu32 [T + NEAR_X + rsi * 4], zmm0
    vmovdqu32 [T + NEAR_Y + rsi * 4], zmm1
    vmovups [T + NEAR_FX + rsi * 4], zmm2
    vmovups [T + NEAR_FY + rsi * 4], zmm3
    vmovups [T + NEAR_FL + rsi * 4], zmm5
    vmovdqu32 [T + NEAR_ID + rsi * 4], zmm4
    kmovw eax, k1
    popcnt eax, eax
    add esi, eax
    mov [T + TC.nnear], esi
    jmp %%none
%%full:
    mov dword [T + TC.near_full], 1
%%none:
%endmacro
%endif

%macro BLOCK_WHOLE 0
    TRY_BLOCK 0
%endmacro
%macro REACH_BOX 0
%ifdef AVX2
%assign side 0
%rep 4
    vpbroadcastd ymm0, [T + SCRATCH + 160 + (side >> 1) * 4 + (side & 1) * 8]
    vmovdqa [T + SCRATCH + side * 32], ymm0
%assign side side + 1
%endrep
    lea r8, [pack8]
%else
    vmovdqa32 zmm31, [iota]
%endif
%endmacro

reach_edges:
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    lea edx, [r12 + REACH_EDGES]
    mov eax, [T + TC.hi]
    cmp edx, eax
    cmova edx, eax
    mov [T + TC.reach_end], edx
    mov dword [T + TC.ncore_reach], -1
    mov eax, edx
    sub eax, r12d
%ifdef AVX2
    SPLATD mm6, eax
    vpcmpgtd ymm7, ymm6, [iota + 32]
    vpcmpgtd ymm6, ymm6, [iota]
    vpbroadcastd ymm0, [r8 + rdx * 4]
    vpbroadcastd ymm1, [r9 + rdx * 4]
    vpblendvb ymm2, ymm0, [r8 + r12 * 4], ymm6
    vpblendvb ymm3, ymm0, [r8 + r12 * 4 + 32], ymm7
    vpblendvb ymm4, ymm1, [r9 + r12 * 4], ymm6
    vpblendvb ymm5, ymm1, [r9 + r12 * 4 + 32], ymm7
    vpminsd ymm6, ymm2, ymm3
    vpmaxsd ymm2, ymm2, ymm3
    vpminsd ymm7, ymm4, ymm5
    vpmaxsd ymm4, ymm4, ymm5
    vpminsd ymm6, ymm6, ymm0
    vpmaxsd ymm2, ymm2, ymm0
    vpminsd ymm7, ymm7, ymm1
    vpmaxsd ymm4, ymm4, ymm1
    vextracti128 xmm0, ymm6, 1
    vextracti128 xmm1, ymm2, 1
    vextracti128 xmm3, ymm7, 1
    vextracti128 xmm5, ymm4, 1
    vpminsd xmm0, xmm0, xmm6
    vpmaxsd xmm1, xmm1, xmm2
    vpminsd xmm3, xmm3, xmm7
    vpmaxsd xmm5, xmm5, xmm4
%else
    mov ecx, 0xFFFF
    bzhi ecx, ecx, eax
    kmovw k1, ecx
    vpbroadcastd zmm0, [r8 + rdx * 4]
    vpbroadcastd zmm1, [r9 + rdx * 4]
    vmovdqa32 zmm2, zmm0
    vmovdqa32 zmm3, zmm1
    vmovdqu32 zmm2{k1}, [r8 + r12 * 4]
    vmovdqu32 zmm3{k1}, [r9 + r12 * 4]
    vpminsd zmm4, zmm2, zmm0
    vpmaxsd zmm5, zmm2, zmm0
    vpminsd zmm6, zmm3, zmm1
    vpmaxsd zmm7, zmm3, zmm1
    vextracti64x4 ymm0, zmm4, 1
    vextracti64x4 ymm1, zmm5, 1
    vextracti64x4 ymm2, zmm6, 1
    vextracti64x4 ymm3, zmm7, 1
    vpminsd ymm4, ymm4, ymm0
    vpmaxsd ymm5, ymm5, ymm1
    vpminsd ymm6, ymm6, ymm2
    vpmaxsd ymm7, ymm7, ymm3
    vextracti128 xmm0, ymm4, 1
    vextracti128 xmm1, ymm5, 1
    vextracti128 xmm2, ymm6, 1
    vextracti128 xmm3, ymm7, 1
    vpminsd xmm0, xmm0, xmm4
    vpmaxsd xmm1, xmm1, xmm5
    vpmaxsd xmm5, xmm3, xmm7
    vpminsd xmm3, xmm2, xmm6
%endif
    vpunpckldq xmm2, xmm0, xmm3
    vpunpckhdq xmm0, xmm0, xmm3
    vpunpckldq xmm4, xmm1, xmm5
    vpunpckhdq xmm1, xmm1, xmm5
    vpminsd xmm0, xmm0, xmm2
    vpmaxsd xmm1, xmm1, xmm4
    vpshufd xmm2, xmm0, 0x4E
    vpshufd xmm3, xmm1, 0x4E
    vpminsd xmm0, xmm0, xmm2
    vpmaxsd xmm1, xmm1, xmm3
    vpbroadcastd xmm2, [T + TC.reach_margin]
    vpsubd xmm0, xmm0, xmm2
    vpaddd xmm1, xmm1, xmm2
    vpunpckldq xmm0, xmm0, xmm1
    vmovdqu [T + SCRATCH + 160], xmm0
    vmovdqu [T + TC.reach_box], xmm0
    lea rbx, [T + SRC_BLOCKS]
    REACH_BOX
    GATHER_REACH SRC_GROUPS, src_groups, REACH, nreach
    ret

sweep:
    push r13
    push r14
    call .run
    pop r14
    pop r13
    ret
.run:
    cmp r12d, [T + TC.reach_end]
    jb .reached
    call reach_edges
.reached:
    mov dword [T + TC.nnear], 0
    mov dword [T + TC.near_full], 0
    mov rsi, [T + TC.src]
    mov r8, [rsi + SET.x]
    mov r9, [rsi + SET.y]
    lea rbx, [T + SRC_BLOCKS]
    lea r10, [T + FX]
    lea r11, [T + FY]
    lea rdi, [T + FL]
    vmovsd xmm1, [T + UX + r12 * 8]
    vmovsd xmm2, [T + UY + r12 * 8]
    vmovsd xmm3, [T + TC.sm_lo]
    vaddsd xmm4, xmm3, [T + TC.sm_span]
    vmovsd xmm5, [T + TC.md_rmax]
    vcvtsd2ss xmm6, xmm3, xmm3
    vmovss [T + SCRATCH + 200], xmm6
    vcvtsd2ss xmm6, xmm4, xmm4
    vmovss [T + SCRATCH + 204], xmm6
    vmovsd xmm7, [sweep_grow]
    vfmadd213sd xmm7, xmm5, [sweep_slack]
    vcvtsd2ss xmm6, xmm7, xmm7
    vmovss [T + SCRATCH + 208], xmm6
    mov eax, [r8 + r12 * 4]
    mov ecx, [r9 + r12 * 4]
    vcvtsi2sd xmm8, xmm8, eax
    vcvtsi2sd xmm9, xmm9, ecx
    vfnmadd231sd xmm8, xmm5, xmm2
    vfmadd231sd xmm9, xmm5, xmm1
    vmovapd xmm10, xmm8
    vfmadd231sd xmm10, xmm3, xmm1
    vfmadd231sd xmm8, xmm4, xmm1
    vmovapd xmm11, xmm9
    vfmadd231sd xmm11, xmm3, xmm2
    vfmadd231sd xmm9, xmm4, xmm2
    vminsd xmm12, xmm10, xmm8
    vmaxsd xmm10, xmm10, xmm8
    vminsd xmm13, xmm11, xmm9
    vmaxsd xmm11, xmm11, xmm9
    vsubsd xmm12, xmm12, xmm7
    vaddsd xmm10, xmm10, xmm7
    vsubsd xmm13, xmm13, xmm7
    vaddsd xmm11, xmm11, xmm7
    vcvtsd2si edx, xmm12
    mov [T + SCRATCH + 160], edx
    vcvtsd2si edx, xmm10
    mov [T + SCRATCH + 164], edx
    vcvtsd2si edx, xmm13
    mov [T + SCRATCH + 168], edx
    vcvtsd2si edx, xmm11
    mov [T + SCRATCH + 172], edx
    SWEEP_CONSTANTS
%ifdef AVX2
%assign side 0
%rep 4
    vpbroadcastd ymm0, [T + SCRATCH + 160 + (side >> 1) * 4 + (side & 1) * 8]
    vmovdqa [T + SCRATCH + side * 32], ymm0
%assign side side + 1
%endrep
%endif
    WALK_REACH REACH, nreach, SWEEP_BLOCK
    ret

ball_near:
    cmp dword [T + TC.near_full], 0
    jne ball
    mov dword [T + TC.swept], 1
    jmp ball.start
ball:
    mov dword [T + TC.swept], 0
    cmp r12d, [T + TC.reach_end]
    jb .start
    vmovsd [T + SCRATCH + 216], xmm0
    call reach_edges
    vmovsd xmm0, [T + SCRATCH + 216]
.start:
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
    BALL_SETUP
    lea rbx, [T + SRC_BLOCKS]
    lea r10, [T + FX]
    lea r11, [T + FY]
    lea rdi, [T + FL]
    cmp dword [T + TC.swept], 0
    je .search
    lea r8, [T + NEAR_X]
    lea r9, [T + NEAR_Y]
    lea r10, [T + NEAR_FX]
    lea r11, [T + NEAR_FY]
    lea rdi, [T + NEAR_FL]
    xor edx, edx
.near:
    TRY_BLOCK 1
%ifndef AVX2
    add edx, 16
%endif
    cmp edx, [T + TC.nnear]
    jb .near
    jmp .ball_end
.search:
    BALL_BOX
    lea rdi, [T + FL]
    WALK_REACH REACH, nreach, BLOCK_WHOLE
.ball_end:
    xor eax, eax
%ifdef AVX2
    vcvtss2sd xmm14, xmm14, xmm14
%else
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

%ifndef AVX2
%macro NEAR_BLOCK 0
    mov edi, [rbx + rdx * 4 + B_MASK]
    shl edx, 4
%%half:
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
    jnz %%half
%endmacro
%endif
near_core:
    cmp dword [T + TC.setE + SET.nc], 0
    je .clear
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
    lea rdi, [T + CORE_GROUPS]
    call make_groups
    mov [T + TC.core_groups], eax
    pop rbp
    pop r13
    pop r12
.ready:
    cmp dword [T + TC.ncore_reach], 0
    jge .gathered
    push rsi
    vmovdqu xmm0, [T + TC.reach_box]
    vmovdqu [T + SCRATCH + 160], xmm0
    REACH_BOX
    GATHER_REACH CORE_GROUPS, core_groups, CORE_REACH, ncore_reach
    pop rsi
.gathered:
    vmovsd xmm6, [tie_near]
    cmp dword [T + TC.med_role], ROLE_GAP
    jne .reach
    vmovsd xmm6, [T + TC.span]
    vmulsd xmm6, xmm6, [half]
    vaddsd xmm6, xmm6, [T + TC.save + 136]
.reach:
    lea r8, [T + E_X]
    lea r9, [T + E_Y]
%ifdef AVX2
%include "src-avx2/near.inc"
%else
    vbroadcastsd zmm16, [T + TC.cx]
    vbroadcastsd zmm17, [T + TC.cy]
    vcvtsd2si eax, [T + TC.cx]
    vcvtsd2si ecx, [T + TC.cy]
    vcvtsd2si edx, xmm6
    lea edi, [rax + rdx]
    sub eax, edx
    mov [T + SCRATCH + 160], eax
    mov [T + SCRATCH + 164], edi
    lea edi, [rcx + rdx]
    sub ecx, edx
    mov [T + SCRATCH + 168], ecx
    mov [T + SCRATCH + 172], edi
    vbroadcastsd zmm18, xmm6
    vmulpd zmm18, zmm18, zmm18
    vbroadcastsd zmm19, [one]
    vpxorq zmm20, zmm20, zmm20
%endif
    WALK_REACH CORE_REACH, ncore_reach, NEAR_BLOCK
.clear:
    mov eax, 1
    ret
.touching:
    pop rbp
    xor eax, eax
    ret

mgrid_add:
    cmp dword [T + TC.mgrid_on], 0
    jne .insert
    cmp edx, 31
    jb .done
    push rax
    push rcx
    push rdx
    push rsi
    push rdi
    lea rdi, [T + MGRID_HEAD]
    vpcmpeqd ymm0, ymm0, ymm0
    mov ecx, 512
.fill:
    vmovdqa [rdi], ymm0
    add rdi, 32
    dec ecx
    jnz .fill
    mov dword [T + TC.nbucket], 0
    mov dword [T + TC.mgrid_on], 1
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
    mov r11d, edx
    xor edx, edx
.seed:
    mov eax, [rsi + rdx * 4]
    mov ecx, [rdi + rdx * 4]
    call .insert
    inc edx
    cmp edx, r11d
    jbe .seed
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rax
    ret
.insert:
    mov r8d, eax
    sar r8d, 17
    and r8d, 63
    shl r8d, 6
    mov r9d, ecx
    sar r9d, 17
    and r9d, 63
    or r8d, r9d
    lea r10, [T + MGRID_HEAD]
    mov r9d, [r10 + r8 * 4]
    test r9d, r9d
    js .fresh
    lea r10, [T + r9 + MGRID_BUCKETS]
    mov r9d, [r10 + BUCKET_COUNT]
    cmp r9d, 8
    je .full
    mov [r10 + r9 * 4 + BUCKET_X], eax
    mov [r10 + r9 * 4 + BUCKET_Y], ecx
    mov [r10 + r9 * 4 + BUCKET_ID], edx
    inc r9d
    mov [r10 + BUCKET_COUNT], r9d
    ret
.full:
    lea r10, [T + MGRID_HEAD]
    mov r9d, [r10 + r8 * 4]
.fresh:
    push rbx
    mov ebx, [T + TC.nbucket]
    mov [r10 + r8 * 4], ebx
    lea r10, [T + rbx + MGRID_BUCKETS]
    add ebx, BUCKET_BYTES
    mov [T + TC.nbucket], ebx
    pop rbx
    vpbroadcastd ymm0, [int_max]
    vmovdqa [r10 + BUCKET_ID], ymm0
    mov [r10 + BUCKET_X], eax
    mov [r10 + BUCKET_Y], ecx
    mov [r10 + BUCKET_ID], edx
    mov [r10 + BUCKET_NEXT], r9d
    mov dword [r10 + BUCKET_COUNT], 1
.done:
    ret

near_scan:
    vmovsd xmm0, [T + TC.span]
    vmulsd xmm0, xmm0, [medial_near]
    vmaxsd xmm0, xmm0, [medial_reach]
    cmp dword [T + TC.mgrid_on], 0
    je .linear
    vcvtsd2si r10d, xmm0
    inc r10d
    cmp r10d, 131072
    jae .linear
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
    mov r8d, [T + TC.nmed]
    lea r9d, [r8 - 5]
    mov r8d, [T + TC.med_start]
    cmp r9d, r8d
    cmovl r9d, r8d
    test r9d, r9d
    jle .clear
    vmulsd xmm0, xmm0, xmm0
    vcvtsd2ss xmm0, xmm0, xmm0
    push rbp
    push r12
    push r13
    push r14
    SPLATD mm3, eax
    SPLATD mm4, ecx
    SPLATD mm5, r9d
    vbroadcastss ymm0, xmm0
    vpcmpeqd ymm1, ymm1, ymm1
    mov r8d, eax
    sub r8d, r10d
    sar r8d, 17
    mov r11d, eax
    add r11d, r10d
    sar r11d, 17
    mov r12d, ecx
    sub r12d, r10d
    sar r12d, 17
    mov r13d, ecx
    add r13d, r10d
    sar r13d, 17
.hx:
    mov r14d, r12d
.hy:
    mov edx, r8d
    and edx, 63
    shl edx, 6
    mov ebp, r14d
    and ebp, 63
    or edx, ebp
    mov edx, [T + MGRID_HEAD + rdx * 4]
    test edx, edx
    js .hy_next
.hbucket:
    lea rbp, [T + rdx + MGRID_BUCKETS]
    vpsubd ymm6, ymm3, [rbp + BUCKET_X]
    vpsubd ymm7, ymm4, [rbp + BUCKET_Y]
    vmovdqa ymm8, [rbp + BUCKET_ID]
    vcvtdq2ps ymm6, ymm6
    vcvtdq2ps ymm7, ymm7
    vmulps ymm6, ymm6, ymm6
    vfmadd231ps ymm6, ymm7, ymm7
    vcmpps ymm7, ymm6, ymm0, 1
    vpcmpgtd ymm9, ymm5, ymm8
    vpand ymm7, ymm7, ymm9
    vpminud ymm8, ymm1, ymm8
    vblendvps ymm1, ymm1, ymm8, ymm7
    mov edx, [rbp + BUCKET_NEXT]
    test edx, edx
    jns .hbucket
.hy_next:
    inc r14d
    cmp r14d, r13d
    jle .hy
    inc r8d
    cmp r8d, r11d
    jle .hx
    pop r14
    pop r13
    pop r12
    pop rbp
    vmovmskps edx, ymm1
    cmp edx, 255
    je .clear
    vextracti128 xmm6, ymm1, 1
    vpminud xmm1, xmm1, xmm6
    vpshufd xmm6, xmm1, 0x4E
    vpminud xmm1, xmm1, xmm6
    vpshufd xmm6, xmm1, 0xB1
    vpminud xmm1, xmm1, xmm6
    vmovd edx, xmm1
    and edx, -16
%ifdef AVX2
    SPLATD mm1, eax
    SPLATD mm2, ecx
%else
    vbroadcastss zmm0, xmm0
    vpbroadcastd zmm1, eax
    vpbroadcastd zmm2, ecx
%endif
    jmp .near
.linear:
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

clear_ahead:
    cmp dword [T + TC.mgrid_on], 0
    je .done
    vmovupd ymm0, [T + TC.sm_from]
    vmovupd ymm1, [T + TC.sm_slope]
    vmovupd ymm2, [T + TC.cx]
    vextractf128 xmm3, ymm0, 1
    vextractf128 xmm4, ymm2, 1
    vmaxpd xmm3, xmm3, xmm4
    vunpckhpd xmm3, xmm3, xmm3
    vmulsd xmm3, xmm3, [medial_near]
    vmaxsd xmm3, xmm3, [medial_reach]
    vaddsd xmm3, xmm3, [clear_slack]
    vucomisd xmm3, [clear_most]
    jae .done
    vmulpd xmm4, xmm1, xmm1
    vhaddpd xmm4, xmm4, xmm4
    vmulsd xmm4, xmm4, [clear_steps]
    vmulsd xmm5, xmm3, xmm3
    vucomisd xmm4, xmm5
    jb .done
    mov ecx, [T + TC.nmed]
    lea edx, [rcx - 5]
    mov eax, [T + TC.med_start]
    cmp edx, eax
    cmovl edx, eax
    vcvtpd2dq xmm6, xmm0
    vpbroadcastd ymm7, xmm6
    vpshufd xmm6, xmm6, 0x55
    vpbroadcastd ymm6, xmm6
    vmovdqu ymm8, [T + MD_X + rcx * 4 - 32]
    vmovdqu ymm9, [T + MD_Y + rcx * 4 - 32]
    vpsubd ymm8, ymm8, ymm7
    vpsubd ymm9, ymm9, ymm6
    vcvtdq2ps ymm8, ymm8
    vcvtdq2ps ymm9, ymm9
    vcvtpd2ps xmm6, xmm1
    vbroadcastss ymm7, xmm6
    vpermilps xmm6, xmm6, 0x55
    vbroadcastss ymm6, xmm6
    vmovups ymm10, [clear_lanes]
    vfmsub231ps ymm8, ymm10, ymm7
    vfmsub231ps ymm9, ymm10, ymm6
    vmulps ymm10, ymm8, ymm8
    vfmadd231ps ymm10, ymm9, ymm9
    vmulps ymm8, ymm8, ymm7
    vfmadd231ps ymm8, ymm9, ymm6
    vcvtsd2ss xmm5, xmm5, xmm5
    vbroadcastss ymm5, xmm5
    vcmpps ymm10, ymm10, ymm5, 13
    vcmpps ymm8, ymm8, [clear_zero], 13
    vandps ymm10, ymm10, ymm8
    vmovmskps eax, ymm10
    not eax
    movzx eax, al
    mov r8d, ecx
    sub r8d, edx
    mov r9d, 8
    sub r9d, r8d
    shrx eax, eax, r9d
    test eax, eax
    jnz .done
    vaddpd xmm4, xmm0, xmm1
    vminpd xmm5, xmm4, xmm2
    vmaxpd xmm4, xmm4, xmm2
    vmovddup xmm3, xmm3
    vsubpd xmm5, xmm5, xmm3
    vaddpd xmm4, xmm4, xmm3
    vcvtpd2dq xmm5, xmm5
    vcvtpd2dq xmm4, xmm4
    vpbroadcastd ymm8, xmm5
    vpbroadcastd ymm9, xmm4
    vpsrad xmm6, xmm5, 17
    vpsrad xmm7, xmm4, 17
    vpshufd xmm5, xmm5, 0x55
    vpshufd xmm4, xmm4, 0x55
    vpbroadcastd ymm10, xmm5
    vpbroadcastd ymm11, xmm4
    SPLATD mm12, edx
    vpxor xmm13, xmm13, xmm13
    vmovd r8d, xmm6
    vpextrd r9d, xmm6, 1
    vmovd r10d, xmm7
    vpextrd r11d, xmm7, 1
.column:
    mov ecx, r9d
.cell:
    mov eax, r8d
    mov edx, ecx
    and eax, 63
    and edx, 63
    shl eax, 6
    or eax, edx
    mov eax, [T + MGRID_HEAD + rax * 4]
    test eax, eax
    js .cell_next
.bucket:
    lea rdx, [T + rax + MGRID_BUCKETS]
    vmovdqa ymm0, [rdx + BUCKET_X]
    vmovdqa ymm1, [rdx + BUCKET_Y]
    vpcmpgtd ymm2, ymm0, ymm8
    vpcmpgtd ymm3, ymm9, ymm0
    vpcmpgtd ymm4, ymm1, ymm10
    vpcmpgtd ymm5, ymm11, ymm1
    vpcmpgtd ymm6, ymm12, [rdx + BUCKET_ID]
    vpand ymm2, ymm2, ymm3
    vpand ymm4, ymm4, ymm5
    vpand ymm2, ymm2, ymm6
    vpand ymm2, ymm2, ymm4
    vpor ymm13, ymm13, ymm2
    mov eax, [rdx + BUCKET_NEXT]
    test eax, eax
    jns .bucket
.cell_next:
    inc ecx
    cmp ecx, r11d
    jle .cell
    inc r8d
    cmp r8d, r10d
    jle .column
    vptest ymm13, ymm13
    jnz .done
    mov eax, [T + TC.sm_left]
    mov [T + TC.md_clear], eax
.done:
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
    mov dword [T + TC.md_clear], 0
    push rax
    push rcx
    call flush_medial
    pop rcx
    pop rax
.fresh:
    cmp dword [T + TC.md_clear], 0
    jne .cleared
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
    call mgrid_add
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
.cleared:
    dec dword [T + TC.md_clear]
    lea rsi, [T + MD_X]
    lea rdi, [T + MD_Y]
    jmp .alone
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
    mov r11d, [rdi + rdx * 4]
    mov [rdi + rcx * 4], r11d
    lea rsi, [T + MD_W]
    mov r8d, [rsi + rdx * 4]
    mov [rsi + rcx * 4], r8d
    push rdx
    mov edx, ecx
    mov ecx, r11d
    call mgrid_add
    mov ecx, edx
    pop rdx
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
    cmp dword [T + TC.med_role], ROLE_OUTER
    jne .angle
    vsubpd xmm4, xmm3, xmm2
    vmulpd xmm5, xmm4, xmm2
    vhaddpd xmm5, xmm5, xmm5
    vxorpd xmm6, xmm6, xmm6
    vucomisd xmm5, xmm6
    jae .angle
    vmulpd xmm4, xmm4, xmm4
    vhaddpd xmm4, xmm4, xmm4
    vmovsd xmm6, [medial_space]
    vmulsd xmm6, xmm6, xmm6
    vucomisd xmm4, xmm6
    jb .point
.angle:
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
    vsubsd xmm9, xmm9, [corner_inset]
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
