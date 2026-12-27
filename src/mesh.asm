%macro CHUNK_RANGE 0
    mov ecx, [chunk_size]
    imul rcx, rax
    mov edx, [ntri]
    sub edx, ecx
    mov eax, [chunk_size]
    cmp edx, eax
    cmova edx, eax
    imul rsi, rcx, 50
    add rsi, [tris]
%endmacro

%ifdef AVX2
%include "src-avx2/bbox.inc"
%else
%macro BBOX_SPIN 2
    vxorps ymm12, %2, ymm28
    vmulps ymm12, ymm12, ymm30
    vmulps ymm13, %1, ymm30
    vfmadd231ps ymm12, %1, ymm29
    vfmadd231ps ymm13, %2, ymm29
    vmovaps %1, ymm12
    vmovaps %2, ymm13
%endmacro
%macro HMINPS8 2
    vextractf32x4 xmm12, %1, 1
    vminps xmm12, xmm12, %2
    vpermilps xmm13, xmm12, 0x4E
    vminps xmm12, xmm12, xmm13
    vpermilps xmm13, xmm12, 0xB1
    vminss xmm12, xmm12, xmm13
%endmacro
%macro HMAXPS8 2
    vextractf32x4 xmm12, %1, 1
    vmaxps xmm12, xmm12, %2
    vpermilps xmm13, xmm12, 0x4E
    vmaxps xmm12, xmm12, xmm13
    vpermilps xmm13, xmm12, 0xB1
    vmaxss xmm12, xmm12, xmm13
%endmacro

phase_bbox:
    vbroadcastss ymm16, [plus_inf]
    vmovaps ymm17, ymm16
    vmovaps ymm18, ymm16
    vbroadcastss ymm19, [minus_inf]
    vmovaps ymm20, ymm19
    vmovaps ymm21, ymm19
    vxorps xmm22, xmm22, xmm22
    vxorps xmm23, xmm23, xmm23
    vpxord zmm27, zmm27, zmm27
    vpbroadcastd ymm28, [int_min]
    vbroadcastss ymm29, [rot_c]
    vbroadcastss ymm30, [rot_s]
    mov rax, [tris]
    vmovups xmm4, [rax]
    cmp dword [rot_s], 0
    je .ref_ready
    vpermilps xmm5, xmm4, 0xE1
    vxorps xmm5, xmm5, [rotate_flip]
    vmulps xmm5, xmm5, xmm30
    vfmadd231ps xmm5, xmm4, xmm29
    vblendps xmm4, xmm4, xmm5, 3
.ref_ready:
    vbroadcastss ymm24, xmm4
    vpermilps xmm5, xmm4, 0x55
    vbroadcastss ymm25, xmm5
    vpermilps xmm5, xmm4, 0xAA
    vbroadcastss ymm26, xmm5
.claim:
    mov eax, 1
    lock xadd [next_tri], eax
    cmp eax, [nchunks]
    jae .done
    mov rbx, [T + TC.overflow]
    lea r8, [chunk_spans]
    mov [r8 + rax * 8], rbx
    CHUNK_RANGE
    lea eax, [rdx + 7]
    and eax, -8
    lea rax, [rbx + rax * 8]
    mov [T + TC.overflow], rax
    mov ecx, edx
    cmp ecx, 8
    jb .tail
    mov eax, 0xFF
    kmovb k1, eax
.vec8:
    vmovups ymm0, [rsi]
    vmovups ymm1, [rsi + 50]
    vmovups ymm2, [rsi + 100]
    vmovups ymm3, [rsi + 150]
    vinsertf64x4 zmm0, zmm0, [rsi + 200], 1
    vinsertf64x4 zmm1, zmm1, [rsi + 250], 1
    vinsertf64x4 zmm2, zmm2, [rsi + 300], 1
    vinsertf64x4 zmm3, zmm3, [rsi + 350], 1
    vunpcklps zmm4, zmm0, zmm1
    vunpckhps zmm5, zmm0, zmm1
    vunpcklps zmm6, zmm2, zmm3
    vunpckhps zmm7, zmm2, zmm3
    vunpcklpd zmm0, zmm4, zmm6
    vunpckhpd zmm1, zmm4, zmm6
    vunpcklpd zmm2, zmm5, zmm7
    vunpckhpd zmm3, zmm5, zmm7
%assign col 0
%rep 4
    vshuff32x4 zmm%[col], zmm%[col], zmm%[col], 0xD8
%assign col col + 1
%endrep
    vextractf64x4 ymm4, zmm0, 1
    vextractf64x4 ymm5, zmm1, 1
    vextractf64x4 ymm6, zmm2, 1
    vextractf64x4 ymm7, zmm3, 1
    vmovss xmm8, [rsi + 32]
    vinsertps xmm8, xmm8, [rsi + 82], 0x10
    vinsertps xmm8, xmm8, [rsi + 132], 0x20
    vinsertps xmm8, xmm8, [rsi + 182], 0x30
    vmovss xmm9, [rsi + 232]
    vinsertps xmm9, xmm9, [rsi + 282], 0x10
    vinsertps xmm9, xmm9, [rsi + 332], 0x20
    vinsertps xmm9, xmm9, [rsi + 382], 0x30
    vinsertf128 ymm8, ymm8, xmm9, 1
    cmp dword [rot_s], 0
    je .straight
    BBOX_SPIN ymm0, ymm1
    BBOX_SPIN ymm3, ymm4
    BBOX_SPIN ymm6, ymm7
.straight:
    vminps ymm16, ymm0, ymm16
    vminps ymm16, ymm3, ymm16
    vminps ymm16, ymm6, ymm16
    vmaxps ymm19, ymm0, ymm19
    vmaxps ymm19, ymm3, ymm19
    vmaxps ymm19, ymm6, ymm19
    vminps ymm17, ymm1, ymm17
    vminps ymm17, ymm4, ymm17
    vminps ymm17, ymm7, ymm17
    vmaxps ymm20, ymm1, ymm20
    vmaxps ymm20, ymm4, ymm20
    vmaxps ymm20, ymm7, ymm20
    vminps ymm14, ymm2, ymm5
    vmaxps ymm15, ymm2, ymm5
    vminps ymm14, ymm14, ymm8
    vmaxps ymm15, ymm15, ymm8
    vmovups [rbx], ymm14
    vmovups [rbx + 32], ymm15
    add rbx, 64
    vminps ymm18, ymm18, ymm14
    vmaxps ymm21, ymm21, ymm15
    vmulps ymm9, ymm0, ymm23
    vmulps ymm10, ymm3, ymm23
    vmulps ymm11, ymm6, ymm23
    vfmadd231ps ymm9, ymm1, ymm23
    vfmadd231ps ymm10, ymm4, ymm23
    vfmadd231ps ymm11, ymm7, ymm23
    vfmadd231ps ymm9, ymm2, ymm23
    vfmadd231ps ymm10, ymm5, ymm23
    vfmadd231ps ymm11, ymm8, ymm23
    vorps ymm9, ymm9, ymm10
    vorps ymm22, ymm22, ymm11
    vorps ymm22, ymm22, ymm9
    vsubps ymm0, ymm0, ymm24
    vsubps ymm1, ymm1, ymm25
    vsubps ymm2, ymm2, ymm26
    vsubps ymm3, ymm3, ymm24
    vsubps ymm4, ymm4, ymm25
    vsubps ymm5, ymm5, ymm26
    vsubps ymm6, ymm6, ymm24
    vsubps ymm7, ymm7, ymm25
    vsubps ymm8, ymm8, ymm26
    vmulps ymm9, ymm4, ymm8
    vfnmadd231ps ymm9, ymm5, ymm7
    vmulps ymm9, ymm9, ymm0
    vmulps ymm10, ymm5, ymm6
    vfnmadd231ps ymm10, ymm3, ymm8
    vmulps ymm10, ymm10, ymm1
    vmulps ymm11, ymm3, ymm7
    vfnmadd231ps ymm11, ymm4, ymm6
    vmulps ymm11, ymm11, ymm2
    vcvtps2pd zmm9, ymm9
    vcvtps2pd zmm10, ymm10
    vcvtps2pd zmm11, ymm11
    vaddpd zmm27{k1}, zmm27, zmm9
    vaddpd zmm27{k1}, zmm27, zmm10
    vaddpd zmm27{k1}, zmm27, zmm11
    add rsi, 400
    sub ecx, 8
    cmp ecx, 8
    jae .vec8
    test ecx, ecx
    jz .claim
.tail:
    mov eax, 0xFF
    bzhi eax, eax, ecx
    kmovb k1, eax
    lea rdi, [T + SCRATCH]
    xor edx, edx
.pad:
    vmovups ymm0, [rsi]
    vmovups [rdi], ymm0
    mov eax, [rsi + 32]
    mov [rdi + 32], eax
    lea r8, [rsi + 50]
    dec ecx
    cmovg rsi, r8
    add rdi, 50
    inc edx
    cmp edx, 8
    jb .pad
    lea rsi, [T + SCRATCH]
    mov ecx, 8
    jmp .vec8
.done:
    HMINPS8 ymm16, xmm16
    vmovss [T + TC.bbox_lo], xmm12
    HMINPS8 ymm17, xmm17
    vmovss [T + TC.bbox_lo + 4], xmm12
    HMINPS8 ymm18, xmm18
    vmovss [T + TC.bbox_lo + 8], xmm12
    mov dword [T + TC.bbox_lo + 12], 0
    HMAXPS8 ymm19, xmm19
    vmovss [T + TC.bbox_hi], xmm12
    HMAXPS8 ymm20, xmm20
    vmovss [T + TC.bbox_hi + 4], xmm12
    HMAXPS8 ymm21, xmm21
    vmovss [T + TC.bbox_hi + 8], xmm12
    mov dword [T + TC.bbox_hi + 12], 0
    vcmpps k2, ymm22, ymm22, 3
    kmovw eax, k2
    vextractf64x4 ymm3, zmm27, 1
    vaddpd ymm3, ymm3, ymm27
%endif
    mov [T + TC.bad], eax
    vextractf128 xmm4, ymm3, 1
    vaddsd xmm5, xmm3, xmm4
    vunpckhpd xmm4, xmm4, xmm4
    vaddsd xmm5, xmm5, xmm4
    vunpckhpd xmm3, xmm3, xmm3
    vaddsd xmm5, xmm5, xmm3
    vmovsd [T + TC.volume], xmm5
    ret

plan_chunks:
    mov eax, [ntri]
    xor edx, edx
    mov r8d, 384
    div r8d
    inc eax
    mov edx, 512
    cmp eax, edx
    cmovb eax, edx
    mov [chunk_size], eax
    mov r8d, eax
    mov eax, [ntri]
    lea eax, [rax + r8 - 1]
    xor edx, edx
    div r8d
    mov [nchunks], eax
    ret

check_opposites:
    mov esi, [ntri]
    shl rsi, 3
    call map_pages
    mov r8, rax
    mov r11d, [ntri]
    lea r9, [r8 + r11 * 4 - 4]
    mov r12, [tris]
    mov rsi, r12
    xor r10d, r10d
    xor ebp, ebp
.next:
    inc r10d
    mov rax, [rsi]
    xor rax, [rsi + 12]
    xor rax, [rsi + 24]
    mov ecx, [rsi + 8]
    xor ecx, [rsi + 20]
    xor ecx, [rsi + 32]
    xor rax, rcx
    mov rcx, 0x9E3779B97F4A7C15
    imul rax, rcx
    shr rax, 32
    imul rax, r11
    shr rax, 32
    lea rdi, [r8 + rax * 4]
.probe:
    mov edx, [rdi]
    test edx, edx
    jz .insert
    imul rbx, rdx, 50
    lea rbx, [r12 + rbx - 50]
%assign turn 0
%rep 3
%assign v 0
%rep 3
%assign alt ((turn - v + 3) % 3)
    mov rax, [rsi + 12 * v]
    cmp rax, [rbx + 12 * alt]
    jne .miss%[turn]
    mov eax, [rsi + 12 * v + 8]
    cmp eax, [rbx + 12 * alt + 8]
    jne .miss%[turn]
%assign v v + 1
%endrep
    jmp .pair
.miss%[turn]:
%assign turn turn + 1
%endrep
    lea rdi, [r9 + rdx * 4]
    jmp .probe
.insert:
    mov [rdi], r10d
    inc ebp
    jmp .advance
.pair:
    mov eax, [r9 + rdx * 4]
    mov [rdi], eax
    dec ebp
.advance:
    add rsi, 50
    cmp r10d, r11d
    jb .next
    test ebp, ebp
    jnz .done
    FAIL "panasm: opposite duplicate faces cancel all material"
.done:
    ret

plan_layers:
    vbroadcastss xmm0, [plus_inf]
    vbroadcastss xmm1, [minus_inf]
    vxorpd xmm2, xmm2, xmm2
    xor edx, edx
    mov ecx, [nthreads]
    mov rsi, [arena]
    mov rax, THREAD_BYTES
.reduce:
    vminps xmm0, xmm0, [rsi + TC.bbox_lo]
    vmaxps xmm1, xmm1, [rsi + TC.bbox_hi]
    vaddsd xmm2, xmm2, [rsi + TC.volume]
    or edx, [rsi + TC.bad]
    add rsi, rax
    dec ecx
    jnz .reduce
    test edx, edx
    jz .finite
    FAIL "panasm: the mesh has coordinates that are not numbers"
.finite:
    vxorpd xmm3, xmm3, xmm3
    xor eax, eax
    vucomisd xmm3, xmm2
    seta al
    mov [flip], eax
    test byte [ntri], 1
    jnz .oriented
    vsubps xmm3, xmm1, xmm0
    vcvtps2pd ymm3, xmm3
    vunpckhpd xmm4, xmm3, xmm3
    vmulsd xmm4, xmm4, xmm3
    vextractf128 xmm3, ymm3, 1
    vmulsd xmm4, xmm4, xmm3
    vmulsd xmm4, xmm4, [sample_inv]
    vandpd xmm2, xmm2, [abs_mask]
    vucomisd xmm2, xmm4
    ja .oriented
    call check_opposites
.oriented:
    vcvtps2pd ymm0, xmm0
    vcvtps2pd ymm1, xmm1
    vbroadcastsd ymm2, [arg_scale]
    vmulpd ymm3, ymm0, ymm2
    vmulpd ymm4, ymm1, ymm2
    vsubpd ymm5, ymm4, ymm3
    vmovupd [model_size], xmm5
    vmovsd xmm6, [bed_x]
    vaddsd xmm6, xmm6, [tolerance]
    vucomisd xmm5, xmm6
    ja .large
    vunpckhpd xmm7, xmm5, xmm5
    vmovsd xmm6, [bed_y]
    vaddsd xmm6, xmm6, [tolerance]
    vucomisd xmm7, xmm6
    ja .large
    vaddpd xmm6, xmm3, xmm4
    vmulpd xmm6, xmm6, [half]
    vmovupd xmm7, [bed_x]
    vmulpd xmm7, xmm7, [half]
    vsubpd xmm7, xmm7, xmm6
    vmulpd xmm7, xmm7, [units]
    vmovupd [shift_xy], xmm7
    vmovsd xmm6, [arg_scale]
    vmulsd xmm7, xmm6, [units]
    vmovsd [units_per], xmm7
    vdivsd xmm8, xmm6, [arg_height]
    vmovsd [levels_per], xmm8
    vextractf128 xmm9, ymm0, 1
    vextractf128 xmm10, ymm1, 1
    vmulsd xmm9, xmm9, xmm8
    vmovsd xmm11, [arg_first]
    vdivsd xmm11, xmm11, [arg_height]
    vmovsd xmm12, [one]
    vsubsd xmm11, xmm12, xmm11
    vmulsd xmm12, xmm11, [half]
    vmovsd [first_plane], xmm12
    vsubsd xmm11, xmm11, [half]
    vsubsd xmm9, xmm11, xmm9
    vmovsd [level_shift], xmm9
    vfmadd213sd xmm10, xmm8, xmm9
    vaddsd xmm10, xmm10, [tolerance]
    vucomisd xmm10, [first_plane]
    jb .flat
    vroundsd xmm10, xmm10, xmm10, 9
    vaddsd xmm10, xmm10, [one]
    vmaxsd xmm10, xmm10, [one]
    vcvttsd2si eax, xmm10
    cmp eax, 1
    jl .flat
    cmp eax, MAX_LAYERS
    ja .tall
    mov [nlayers], eax
    mov ecx, eax
    dec ecx
    imul ecx, [height_um]
    add ecx, [first_um]
    cmp ecx, [z_limit]
    ja .tall

    mov ecx, eax
    lea ecx, [rcx * 4 + 64 + 127]
    and ecx, -64
    mov [count_stride], ecx
    mov eax, [nchunks]
    imul rcx, rax
    mov r12, rcx
    mov eax, [nlayers]
    imul eax, eax, LAYER_BYTES
    add rax, 64
    mov r13, rax
    mov eax, [nlayers]
    lea r8, [rax * 8 + 128]
    mov rbp, r8
    lea rsi, [r12 + r13 + 4096]
    lea rsi, [rsi + rbp * 4]
    add rsi, rbp
    call map_pages
    mov [counts], rax
    add rax, r12
    add rax, 63
    and rax, -64
    mov [layers], rax
    add rax, r13
    mov [layer_first], rax
    add rax, rbp
    mov [layer_ended], rax
    add rax, rbp
    mov [layer_buffer], rax
    add rax, rbp
    mov [layer_filament], rax
    add rax, rbp
    mov [plane_bias], rax
    call plan_bias
    call plan_beads
    jmp plan_raster
.large:
    FAIL "panasm: the model is larger than the bed, use --scale or --bed"
.flat:
    FAIL "panasm: the model is thinner than half a layer"
.tall:
    FAIL "panasm: too many layers"

plan_beads:
    vmovsd xmm0, [arg_height]
    vmulsd xmm1, xmm0, [thousand]
    vcvtsd2si eax, xmm1
    mov [height_um], eax
    vmulsd xmm1, xmm0, [round_loss]
    vmovsd xmm2, [width_outer]
    vsubsd xmm2, xmm2, xmm1
    vmovsd xmm3, [width_inner]
    vsubsd xmm3, xmm3, xmm1
    vmovsd [space_outer], xmm2
    vmovsd [space_inner], xmm3
    vmulsd xmm9, xmm3, [units]
    vcvtsd2si eax, xmm9
    mov [rib_pitch], eax
    vmovsd xmm9, [width_inner]
    vmulsd xmm9, xmm9, [units]
    vcvtsd2si eax, xmm9
    imul edx, eax, 5
    shr edx, 3
    mov [rib_reach], edx
    add eax, 10000
    xor edx, edx
    mov ecx, 20000
    div ecx
    mov [rib_clearance], eax
    vmovsd [cap_loss], xmm1
    vsubsd xmm9, xmm1, [first_loss]
    vmovsd [first_spacing], xmm9

    vmovsd xmm4, [arg_infill]
    vdivsd xmm4, xmm4, [hundred]
    cmp dword [pattern], 1
    jne .single
    vmulsd xmm4, xmm4, [half]
.single:
    vmulsd xmm4, xmm4, [fraction_scale]
    vcvtsd2si eax, xmm4
    mov [sparse_rate], eax
    vmovapd xmm7, xmm3
    vmulsd xmm9, xmm7, [units]
    vcvtsd2si eax, xmm9
    mov [axis_step], eax
    vcvtsi2sd xmm9, xmm9, eax
    vmovsd [axis_step_d], xmm9
    vmovsd xmm10, [one]
    vdivsd xmm10, xmm10, xmm9
    vmovsd [axis_inverse], xmm10
    vaddsd xmm8, xmm7, xmm1
    vmulsd xmm9, xmm7, [root2]
    vmulsd xmm9, xmm9, [units]
    vcvtsd2si eax, xmm9
    mov [line_step], eax
    vcvtsi2sd xmm9, xmm9, eax
    vmovsd [line_step_d], xmm9
    vmovsd xmm10, [one]
    vdivsd xmm10, xmm10, xmm9
    vmovsd [line_inverse], xmm10

    lea rdi, [role_width]
    vmovsd xmm9, [width_outer]
    vmovsd [rdi + ROLE_OUTER * 8], xmm9
    vmovsd xmm9, [width_inner]
    vmovsd [rdi + ROLE_INNER * 8], xmm9
    vmovsd [rdi + ROLE_GAP * 8], xmm9
    vmovsd [rdi + ROLE_BOTTOM * 8], xmm8
    vmovsd [rdi + ROLE_SOLID * 8], xmm8
    vmovsd [rdi + ROLE_TOP * 8], xmm8
    vmovsd [rdi + ROLE_SPARSE * 8], xmm9
    vmovsd [rdi + ROLE_BRIDGE * 8], xmm8
    vmovsd [rdi + ROLE_ROOF * 8], xmm8
    vmovsd [rdi + ROLE_OVERHANG * 8], xmm9
    vmovsd [rdi + ROLE_BRIM * 8], xmm9
    vmovsd [rdi + ROLE_SKIRT * 8], xmm9
    vmovsd [rdi + ROLE_SUPPORT * 8], xmm9
    vmovsd [rdi + ROLE_INTERFACE * 8], xmm9
    vmovsd xmm10, [brim]
    vsubsd xmm11, xmm9, [first_loss]
    vdivsd xmm10, xmm10, xmm11
    vcvtsd2si eax, xmm10
    mov [brim_count], eax
    vmulsd xmm9, xmm0, [per_filament]
    vmovsd [flow_per_width], xmm9

    vmovsd xmm11, [half]
    vmulsd xmm9, xmm11, [width_outer]
    vmovsd [step_first], xmm9
    vaddsd xmm9, xmm2, xmm3
    vmulsd xmm9, xmm9, xmm11
    vmovsd [step_second], xmm9
    vaddsd xmm9, xmm3, xmm7
    vmulsd xmm9, xmm9, xmm11
    vmovsd xmm12, [width_inner]
    vmulsd xmm12, xmm12, [wall_overlap]
    vsubsd xmm9, xmm9, xmm12
    vmovsd [step_fill], xmm9
    ret

%ifdef AVX2
%define SPAN_LANES 4
%else
%define SPAN_LANES 8
%endif
%macro CHUNK_COUNT 0
    mov ecx, [chunk_size]
    imul rcx, rax
    mov edx, [ntri]
    sub edx, ecx
    mov eax, [chunk_size]
    cmp edx, eax
    cmova edx, eax
%endmacro

plan_bias:
    mov r8, rax
    mov r10d, [nlayers]
    dec r10d
    jz .bias
    vbroadcastsd ymm6, [levels_per]
    vbroadcastsd ymm7, [level_shift]
    vbroadcastsd ymm9, [abs_mask]
    vbroadcastsd ymm10, [first_plane]
    vbroadcastsd ymm11, [tolerance]
    vxorpd xmm12, xmm12, xmm12
    lea r11, [chunk_spans]
    xor r9d, r9d
.chunk:
    mov eax, r9d
    mov rsi, [r11 + r9 * 8]
    CHUNK_COUNT
    imul r12, rcx, 50
    add r12, [tris]
.batch:
%assign pos 0
%rep SPAN_LANES / 4
    vcvtps2pd ymm0, [rsi + pos]
    vfmadd213pd ymm0, ymm6, ymm7
    vroundpd ymm1, ymm0, 8
    vcmppd ymm2, ymm1, ymm12, 0
    vblendvpd ymm2, ymm1, ymm10, ymm2
    vsubpd ymm0, ymm0, ymm2
    vandpd ymm0, ymm0, ymm9
    vcmppd ymm0, ymm0, ymm11, LE
    vmovmskpd ecx, ymm0
    test ecx, ecx
    jz .next%[pos]
    vcvttpd2dq xmm1, ymm1
    vmovdqu [T + SCRATCH], xmm1
.plane%[pos]:
    tzcnt eax, ecx
    blsr ecx, ecx
    lea ebx, [rax + pos / 4]
    cmp ebx, edx
    jae .next%[pos]
    mov eax, [T + SCRATCH + rax * 4]
    cmp eax, r10d
    jae .skip%[pos]
    vmovss xmm0, [rsi + rbx * 4]
    vucomiss xmm0, [rsi + rbx * 4 + SPAN_LANES * 4]
    mov edi, 1
    jne .mark%[pos]
    imul rdi, rbx, 50
    add rdi, r12
    vcvtps2pd xmm0, [rdi]
    vcvtps2pd xmm1, [rdi + 12]
    vcvtps2pd xmm2, [rdi + 24]
    vsubpd xmm1, xmm1, xmm0
    vsubpd xmm2, xmm2, xmm0
    vpermilpd xmm2, xmm2, 1
    vmulpd xmm1, xmm1, xmm2
    vpermilpd xmm2, xmm1, 1
    vucomisd xmm1, xmm2
    je .skip%[pos]
    setb bl
    xor bl, [flip]
    mov edi, 2
    jz .mark%[pos]
    add edi, edi
.mark%[pos]:
    or [r8 + rax * 8], edi
.skip%[pos]:
    test ecx, ecx
    jnz .plane%[pos]
.next%[pos]:
%assign pos pos + 16
%endrep
    add rsi, SPAN_LANES * 8
    add r12, SPAN_LANES * 50
    sub edx, SPAN_LANES
    jg .batch
    inc r9d
    cmp r9d, [nchunks]
    jb .chunk
.bias:
    mov ecx, [nlayers]
    mov rdx, [tiny]
    xor rdx, [sign_both]
    mov rdi, [tolerance]
.fill:
    cmp dword [r8 + rcx * 8], 3
    mov rax, rdi
    cmove rax, rdx
    mov [r8 + rcx * 8], rax
    dec ecx
    jns .fill
    ret

phase_count:
    mov r10, [plane_bias]
%ifdef AVX2
    vbroadcastsd ymm15, [levels_per]
    vbroadcastsd ymm14, [level_shift]
    vbroadcastsd ymm13, [first_plane]
    vbroadcastsd ymm12, [one]
%else
    vbroadcastsd zmm26, [tiny]
    vbroadcastsd zmm27, [tolerance]
    vbroadcastsd zmm31, [levels_per]
    vbroadcastsd zmm30, [level_shift]
    vbroadcastsd zmm29, [first_plane]
    vbroadcastsd zmm28, [one]
%endif
.claim:
    mov eax, 1
    lock xadd [count_chunk], eax
    cmp eax, [nchunks]
    jae .done
    mov r9d, eax
    mov edi, [count_stride]
    imul rdi, rax
    add rdi, [counts]
    lea rcx, [chunk_spans]
    mov rsi, [rcx + r9 * 8]
    mov rbx, rsi
    CHUNK_COUNT
.vector:
%ifdef AVX2
    vcvtps2pd ymm3, [rsi]
    vcvtps2pd ymm4, [rsi + 16]
    vfmadd213pd ymm3, ymm15, ymm14
    vfmadd213pd ymm4, ymm15, ymm14
    vbroadcastsd ymm0, [tiny]
    vbroadcastsd ymm1, [tolerance]
    vsubpd ymm9, ymm3, ymm0
    vsubpd ymm11, ymm4, ymm0
    vaddpd ymm3, ymm3, ymm1
    vaddpd ymm4, ymm4, ymm1
    vroundpd ymm5, ymm3, 9
    vroundpd ymm7, ymm4, 9
    vcmppd ymm6, ymm5, ymm12, LT
    vcmppd ymm8, ymm7, ymm12, LT
    vblendvpd ymm6, ymm5, ymm13, ymm6
    vblendvpd ymm8, ymm7, ymm13, ymm8
    vcmppd ymm9, ymm9, ymm6, LT
    vcmppd ymm11, ymm11, ymm8, LT
    vaddpd ymm5, ymm5, ymm12
    vaddpd ymm7, ymm7, ymm12
    vcmppd ymm6, ymm3, ymm13, GE
    vcmppd ymm8, ymm4, ymm13, GE
    vandpd ymm9, ymm9, ymm6
    vandpd ymm11, ymm11, ymm8
    vmovmskpd eax, ymm9
    vmovmskpd ecx, ymm11
    vmaxpd ymm5, ymm5, ymm12
    vmaxpd ymm7, ymm7, ymm12
    vandpd ymm5, ymm5, ymm6
    vandpd ymm7, ymm7, ymm8
    vcvttpd2dq xmm0, ymm5
    vcvttpd2dq xmm1, ymm7
    vpslld xmm1, xmm1, 16
    vpor xmm2, xmm1, xmm0
    vmovdqu [rbx], xmm2
%else
    vcvtps2pd zmm3, [rsi]
    vcvtps2pd zmm4, [rsi + 32]
    vfmadd213pd zmm3, zmm31, zmm30
    vfmadd213pd zmm4, zmm31, zmm30
    vsubpd zmm7, zmm3, zmm26
    vsubpd zmm8, zmm4, zmm26
    vaddpd zmm3, zmm3, zmm27
    vaddpd zmm4, zmm4, zmm27
    vrndscalepd zmm5, zmm3, 9
    vrndscalepd zmm6, zmm4, 9
    vcmppd k1, zmm5, zmm28, LT
    vcmppd k4, zmm6, zmm28, LT
    vmovapd zmm9, zmm5
    vmovapd zmm10, zmm6
    vmovapd zmm9{k1}, zmm29
    vmovapd zmm10{k4}, zmm29
    vaddpd zmm5, zmm5, zmm28
    vaddpd zmm6, zmm6, zmm28
    vcmppd k2, zmm3, zmm29, GE
    vcmppd k3, zmm4, zmm29, GE
    vcmppd k1{k2}, zmm7, zmm9, LT
    vcmppd k4{k3}, zmm8, zmm10, LT
    kmovw eax, k1
    kmovw ecx, k4
    vmaxpd zmm5{k2}{z}, zmm5, zmm28
    vmaxpd zmm6{k3}{z}, zmm6, zmm28
    vcvttpd2dq ymm0, zmm5
    vcvttpd2dq ymm1, zmm6
    vpslld ymm1, ymm1, 16
    vpord ymm2, ymm1, ymm0
    vmovdqu [rbx], ymm2
%endif
    mov r8d, eax
    or r8d, ecx
    jz .indexed
    mov r8d, 0x5555
    pdep eax, eax, r8d
    pdep ecx, ecx, r8d
    lea r8d, [rax + rcx * 2]
.tied:
    tzcnt eax, r8d
    blsr r8d, r8d
    movzx ecx, word [rbx + rax * 2]
    cmp qword [r10 + rcx * 8 - 8], 0
    jns .tied_next
    dec word [rbx + rax * 2]
.tied_next:
    test r8d, r8d
    jnz .tied
.indexed:
    cmp edx, SPAN_LANES
    jb .partial
%assign lane 0
%rep SPAN_LANES
    mov eax, [rbx + lane * 4]
    movzx ecx, ax
    shr eax, 16
    inc dword [rdi + rcx * 4]
    dec dword [rdi + rax * 4]
%assign lane lane + 1
%endrep
    add rbx, SPAN_LANES * 4
    add rsi, SPAN_LANES * 8
    sub edx, SPAN_LANES
    jnz .vector
    jmp .prefix_start
.partial:
    mov eax, [rbx]
    add rbx, 4
    movzx ecx, ax
    shr eax, 16
    inc dword [rdi + rcx * 4]
    dec dword [rdi + rax * 4]
    dec edx
    jnz .partial
.prefix_start:
    xor eax, eax
    xor ecx, ecx
    mov edx, [nlayers]
.prefix:
    add eax, [rdi + rcx * 4]
    mov [rdi + rcx * 4], eax
    inc ecx
    cmp ecx, edx
    jb .prefix
    jmp .claim
.done:
    ret

plan_segments:
    mov r8, [layer_first]
    mov r9d, [count_stride]
    mov r10d, [nlayers]
    xor ecx, ecx
    xor ebx, ebx
.block:
    mov rdi, [counts]
    lea rdi, [rdi + rcx * 4]
%macro SEGMENT_OFFSETS 6
    %3 %1, %1, %1
    mov edx, [nchunks]
.total:
    vpaddd %1, %1, [rdi]
    add rdi, r9
    dec edx
    jnz .total
    %4 [T + SCRATCH], %1
    xor edx, edx
.start:
    lea eax, [rcx + rdx]
    cmp eax, r10d
    ja .started
    mov [r8 + rax * 8], rbx
    mov esi, [T + SCRATCH + rdx * 4]
    mov [T + SCRATCH + rdx * 4], ebx
    add rbx, rsi
    inc edx
    cmp edx, %6
    jb .start
.started:
    %4 %1, [T + SCRATCH]
    mov rdi, [counts]
    lea rdi, [rdi + rcx * 4]
    mov edx, [nchunks]
.running:
    %5 %2, [rdi]
    %5 [rdi], %1
    vpaddd %1, %1, %2
    add rdi, r9
    dec edx
    jnz .running
    add ecx, %6
%endmacro
%ifdef AVX2
    SEGMENT_OFFSETS ymm0, ymm1, vpxor, vmovdqu, vmovdqa, 8
%else
    SEGMENT_OFFSETS zmm0, zmm1, vpxord, vmovdqu32, vmovdqa32, 16
%endif
    cmp ecx, r10d
    jbe .block
    mov rax, [r8 + r10 * 8]
    mov rcx, 0xF0000000
    cmp rax, rcx
    ja .large
    lea rsi, [rax * 4 + 4096]
    lea rcx, [rax * 4 + (1 << 20)]
    shr rcx, 21
    mov [warm_pages], ecx
    jz .scattered
    add rsi, 1 << 21
    call map_pages
    add rax, (1 << 21) - 1
    and rax, -(1 << 21)
    jmp .listed
.scattered:
    call map_small
.listed:
    mov [crossed], rax
    mov rsi, KEEP_BLOCKS * BLOCK_BYTES
    call map_small
    mov [keep], rax
    lea rdi, [free_blocks]
    mov ecx, KEEP_BLOCKS / 64
    mov rax, -1
    rep stosq
    mov r8, [layer_first]
    mov r10d, [nlayers]
    lea rdi, [T + SB_KEY]
    xor ecx, ecx
.lpt_fill:
    mov rax, [r8 + rcx * 8 + 8]
    sub rax, [r8 + rcx * 8]
    not eax
    shl rax, 32
    or rax, rcx
    mov [rdi + rcx * 8], rax
    inc ecx
    cmp ecx, r10d
    jb .lpt_fill
    mov r8, rdi
    lea r9, [rdi + r10 * 8]
    cmp r10d, 16
    jbe .lpt_ins
    call qsort_u64
.lpt_ins:
    lea rsi, [r8 + 8]
.lpt_iloop:
    cmp rsi, r9
    jae .lpt_store
    mov rax, [rsi]
    mov rcx, rsi
.lpt_shift:
    mov rdx, [rcx - 8]
    cmp rdx, rax
    jbe .lpt_place
    mov [rcx], rdx
    sub rcx, 8
    cmp rcx, r8
    jne .lpt_shift
.lpt_place:
    mov [rcx], rax
    add rsi, 8
    jmp .lpt_iloop
.lpt_store:
    lea rdi, [layer_order]
    xor ecx, ecx
.lpt_out:
    mov eax, [r8 + rcx * 8]
    mov [rdi + rcx * 4], eax
    inc ecx
    cmp ecx, r10d
    jb .lpt_out
    ret
.large:
    FAIL "panasm: the mesh has too many triangles for this layer height"

phase_cut:
    mov rbx, [crossed]
.claim:
    mov eax, 1
    lock xadd [cut_chunk], eax
    cmp eax, [nchunks]
    jae .done
    mov r9d, eax
    mov edi, [count_stride]
    imul rdi, rax
    add rdi, [counts]
    CHUNK_RANGE
    lea rsi, [chunk_spans]
    mov rsi, [rsi + r9 * 8]
    add edx, ecx
.triangle:
    mov eax, [rsi]
    add rsi, 4
    movzx r8d, ax
    shr eax, 16
    cmp r8d, eax
    je .next
.plane:
    mov r9d, [rdi + r8 * 4]
    mov [rbx + r9 * 4], ecx
    inc r9d
    mov [rdi + r8 * 4], r9d
    inc r8d
    cmp r8d, eax
    jb .plane
.next:
    inc ecx
    cmp ecx, edx
    jb .triangle
    jmp .claim
.done:
    mov rax, PERSIST_OFF
    add rax, T
    mov [T + TC.overflow], rax
    ret

%macro ROWS 1-*
%assign row 0
%rep %0
    mov eax, [rsi + row * 4]
    imul rax, rax, 50
    lea %1, [r8 + rax]
%assign row row + 1
%rotate 1
%endrep
%endmacro
%ifdef AVX2
%include "src-avx2/cut.inc"
%else
%define LANES 8
%macro CUT_CONSTANTS 0
    vbroadcastsd zmm31, [levels_per]
    vbroadcastsd zmm30, [level_shift]
    vbroadcastsd zmm29, [units_per]
    vbroadcastsd zmm23, [shift_xy]
    vbroadcastsd zmm22, [shift_xy + 8]
    vcvtsi2sd xmm21, xmm21, eax
    test eax, eax
    jnz %%plane
    vmovsd xmm21, [first_plane]
%%plane:
    vbroadcastsd zmm21, xmm21
    vbroadcastsd zmm20, xmm15
    vpbroadcastd ymm26, [int_min]
    vbroadcastss ymm25, [rot_c]
    vbroadcastss ymm24, [rot_s]
    xor eax, eax
    sub eax, [flip]
    kmovb k7, eax
%endmacro
%macro SPIN_VERTEX 2
    vxorps ymm27, %2, ymm26
    vmulps ymm27, ymm27, ymm24
    vmulps ymm28, %1, ymm24
    vfmadd231ps ymm27, %1, ymm25
    vfmadd231ps ymm28, %2, ymm25
    vmovaps %1, ymm27
    vmovaps %2, ymm28
%endmacro
%macro ORDER 6
    %1 %5, %2
    %1 %5{k1}, %3
    %1 %5{k4}, %4
    %1 %6, %4
    %1 %6{k2}, %3
    %1 %6{k5}, %2
    vpternlogd %2, %3, %4, 0x96
    vpternlogd %2, %5, %6, 0x96
%endmacro
%macro CUT_BATCH 0
    ROWS r9, r10, r11, r12, r13, r14, rbx, rbp
    vmovups ymm0, [r9]
    vmovups ymm1, [r10]
    vmovups ymm2, [r11]
    vmovups ymm3, [r12]
    vinsertf64x4 zmm0, zmm0, [r13], 1
    vinsertf64x4 zmm1, zmm1, [r14], 1
    vinsertf64x4 zmm2, zmm2, [rbx], 1
    vinsertf64x4 zmm3, zmm3, [rbp], 1
    vunpcklps zmm4, zmm0, zmm1
    vunpckhps zmm5, zmm0, zmm1
    vunpcklps zmm6, zmm2, zmm3
    vunpckhps zmm7, zmm2, zmm3
    vunpcklpd zmm0, zmm4, zmm6
    vunpckhpd zmm1, zmm4, zmm6
    vunpcklpd zmm2, zmm5, zmm7
    vunpckhpd zmm3, zmm5, zmm7
%assign col 0
%rep 4
    vshuff32x4 zmm%[col], zmm%[col], zmm%[col], 0xD8
%assign col col + 1
%endrep
    vextractf64x4 ymm4, zmm0, 1
    vextractf64x4 ymm5, zmm1, 1
    vextractf64x4 ymm6, zmm2, 1
    vextractf64x4 ymm7, zmm3, 1
    vmovss xmm8, [r9 + 32]
    vinsertps xmm8, xmm8, [r10 + 32], 0x10
    vinsertps xmm8, xmm8, [r11 + 32], 0x20
    vinsertps xmm8, xmm8, [r12 + 32], 0x30
    vmovss xmm9, [r13 + 32]
    vinsertps xmm9, xmm9, [r14 + 32], 0x10
    vinsertps xmm9, xmm9, [rbx + 32], 0x20
    vinsertps xmm9, xmm9, [rbp + 32], 0x30
    vinsertf128 ymm8, ymm8, xmm9, 1
    cmp dword [rot_s], 0
    je %%straight
    SPIN_VERTEX ymm0, ymm1
    SPIN_VERTEX ymm3, ymm4
    SPIN_VERTEX ymm6, ymm7
%%straight:
    vcmpps k1, ymm2, ymm5, GT
    vcmpps k2, ymm5, ymm8, GT
    vcmpps k3, ymm2, ymm8, GT
    kandb k4, k2, k3
    kandb k5, k1, k3
    kxorb k6, k1, k2
    kxorb k6, k6, k3
    kxorb k6, k6, k7
    ORDER vmovaps, ymm0, ymm3, ymm6, ymm15, ymm16
    ORDER vmovaps, ymm1, ymm4, ymm7, ymm17, ymm18
    ORDER vmovaps, ymm2, ymm5, ymm8, ymm11, ymm12
    vcvtps2pd zmm9, ymm2
    vcvtps2pd zmm2, ymm11
    vcvtps2pd zmm3, ymm12
    vfmadd213pd zmm2, zmm31, zmm30
    vfmadd213pd zmm9, zmm31, zmm30
    vfmadd213pd zmm3, zmm31, zmm30
    vcvtps2pd zmm6, ymm15
    vcvtps2pd zmm7, ymm17
    vcvtps2pd zmm8, ymm16
    vcvtps2pd zmm11, ymm18
    vcvtps2pd zmm12, ymm0
    vcvtps2pd zmm13, ymm1
    vfmadd213pd zmm6, zmm29, zmm23
    vfmadd213pd zmm7, zmm29, zmm22
    vfmadd213pd zmm8, zmm29, zmm23
    vfmadd213pd zmm11, zmm29, zmm22
    vfmadd213pd zmm12, zmm29, zmm23
    vfmadd213pd zmm13, zmm29, zmm22
    vaddpd zmm14, zmm9, zmm20
    vcmppd k3, zmm21, zmm14, GT
    vmovapd zmm14, zmm6
    vmovapd zmm14{k3}, zmm12
    vmovapd zmm15, zmm7
    vmovapd zmm15{k3}, zmm13
    vmovapd zmm16, zmm2
    vmovapd zmm16{k3}, zmm9
    vmovapd zmm12{k3}, zmm8
    vmovapd zmm13{k3}, zmm11
    vmovapd zmm9{k3}, zmm3
    vsubpd zmm8, zmm8, zmm6
    vsubpd zmm11, zmm11, zmm7
    vsubpd zmm3, zmm3, zmm2
    vsubpd zmm12, zmm12, zmm14
    vsubpd zmm13, zmm13, zmm15
    vsubpd zmm9, zmm9, zmm16
    vsubpd zmm2, zmm21, zmm2
    vsubpd zmm16, zmm21, zmm16
    vdivpd zmm8, zmm8, zmm3
    vdivpd zmm11, zmm11, zmm3
    vdivpd zmm12, zmm12, zmm9
    vdivpd zmm13, zmm13, zmm9
    vfmadd213pd zmm8, zmm2, zmm6
    vfmadd213pd zmm11, zmm2, zmm7
    vfmadd213pd zmm12, zmm16, zmm14
    vfmadd213pd zmm13, zmm16, zmm15
    vcvtpd2dq ymm8, zmm8
    vcvtpd2dq ymm11, zmm11
    vcvtpd2dq ymm12, zmm12
    vcvtpd2dq ymm13, zmm13
    vpblendmd ymm0{k6}, ymm8, ymm12
    vpblendmd ymm1{k6}, ymm11, ymm13
    vpblendmd ymm12{k6}, ymm12, ymm8
    vpblendmd ymm13{k6}, ymm13, ymm11
    vpunpckldq ymm2, ymm0, ymm1
    vpunpckhdq ymm3, ymm0, ymm1
    vpunpckldq ymm4, ymm12, ymm13
    vpunpckhdq ymm5, ymm12, ymm13
    vpunpcklqdq ymm6, ymm2, ymm4
    vpunpckhqdq ymm7, ymm2, ymm4
    vpunpcklqdq ymm8, ymm3, ymm5
    vpunpckhqdq ymm9, ymm3, ymm5
    vmovdqu [rdi], xmm6
    vmovdqu [rdi + 16], xmm7
    vmovdqu [rdi + 32], xmm8
    vmovdqu [rdi + 48], xmm9
    vextracti128 [rdi + 64], ymm6, 1
    vextracti128 [rdi + 80], ymm7, 1
    vextracti128 [rdi + 96], ymm8, 1
    vextracti128 [rdi + 112], ymm9, 1
%endmacro
%endif

cut_layer:
    push rbx
    push rbp
    push rcx
    mov eax, [T + TC.layer]
    mov rsi, [layer_first]
    mov rsi, [rsi + rax * 8]
    shl rsi, 2
    add rsi, [crossed]
    mov rdx, [plane_bias]
    vmovsd xmm15, [rdx + rax * 8]
    CUT_CONSTANTS
    lea rdi, [T + SEGS]
    mov r8, [tris]
.batch:
    cmp ecx, LANES
    jae .load
    lea rdx, [T + SCRATCH]
    xor eax, eax
.pad:
    mov r9d, [rsi]
    mov [rdx + rax * 4], r9d
    lea r10, [rsi + 4]
    dec ecx
    cmovg rsi, r10
    inc eax
    cmp eax, LANES
    jb .pad
    mov rsi, rdx
    xor ecx, ecx
    jmp .loaded
.load:
    sub ecx, LANES
%ifdef AVX2
%define CUT_PF 32
%else
%define CUT_PF 48
%endif
%assign ahead 0
%rep LANES
    mov eax, [rsi + (CUT_PF + ahead) * 4]
    imul rax, rax, 50
    prefetcht0 [r8 + rax]
    prefetcht0 [r8 + rax + 35]
%assign ahead ahead + 1
%endrep
.loaded:
    CUT_BATCH
    add rsi, LANES * 4
    add rdi, LANES * 16
    test ecx, ecx
    jg .batch
    pop rcx
    pop rbp
    pop rbx
    lea rsi, [T + SEGS]
    ret
