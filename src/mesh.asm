%ifdef AVX2
%include "src-avx2/bbox.inc"
%else
%macro ROTATE 1
    cmp dword [rot_s], 0
    je %%done
    vmovdqu32 zmm21, [rotate_idx]
    vpermps zmm21, zmm21, %1
    vxorps zmm21, zmm21, [rotate_flip]
    vmulps zmm21, zmm21, [rot_s]{1to16}
    vfmadd231ps zmm21, %1, [rot_c]{1to16}
    mov eax, 0xdb
    kmovw k7, eax
    vmovaps %1{k7}, zmm21
%%done:
%endmacro

phase_bbox:
    mov eax, 0x1FF
    kmovw k1, eax
    vbroadcastss zmm0, [plus_inf]
    vbroadcastss zmm1, [minus_inf]
    vpxord zmm2, zmm2, zmm2
    vpxord zmm31, zmm31, zmm31
    vxorpd xmm3, xmm3, xmm3
    vmovdqu32 zmm26, [bbox_a]
    vmovdqu32 zmm27, [bbox_b1]
    vmovdqu32 zmm28, [bbox_c1]
    vmovdqu32 zmm29, [bbox_b2]
    vmovdqu32 zmm30, [bbox_c2]
    mov rax, [tris]
    vmovups xmm4, [rax]
    ROTATE zmm4
    vmovups zmm5, [bbox_ref]
    vpermps zmm25, zmm5, zmm4
.claim:
    mov eax, TRI_CHUNK
    lock xadd [next_tri], eax
    mov ecx, [ntri]
    sub ecx, eax
    jbe .done
    mov edx, TRI_CHUNK
    cmp ecx, edx
    cmova ecx, edx
    imul rsi, rax, 50
    add rsi, [tris]
.triangle:
    vmovups zmm4{k1}{z}, [rsi]
    ROTATE zmm4
    vminps zmm0, zmm4, zmm0
    vmaxps zmm1, zmm4, zmm1
    vfmadd231ps zmm2, zmm4, zmm31
    vsubps zmm4, zmm4, zmm25
    vpermps zmm5, zmm27, zmm4
    vpermps zmm6, zmm28, zmm4
    vpermps zmm7, zmm29, zmm4
    vpermps zmm8, zmm30, zmm4
    vmulps xmm5, xmm5, xmm6
    vfnmadd231ps xmm5, xmm7, xmm8
    vmulps xmm5, xmm5, xmm4
    vcvtps2pd ymm5, xmm5
    vaddpd ymm3, ymm3, ymm5
    add rsi, 50
    dec ecx
    jnz .triangle
    jmp .claim
.done:
%macro FOLD3 2
    valignd zmm5, z%1, z%1, 3
    valignd zmm6, z%1, z%1, 6
    %2 x%1, x%1, xmm5
    %2 x%1, x%1, xmm6
%endmacro
    FOLD3 mm0, vminps
    FOLD3 mm1, vmaxps
    vmovups [T + TC.bbox_lo], xmm0
    vmovups [T + TC.bbox_hi], xmm1
    vcmpps k2{k1}, zmm2, zmm2, 3
    kmovw eax, k2
%endif
    mov [T + TC.bad], eax
    vextractf128 xmm4, ymm3, 1
    vaddsd xmm5, xmm3, xmm4
    vunpckhpd xmm3, xmm3, xmm3
    vaddsd xmm5, xmm5, xmm3
    vmovsd [T + TC.volume], xmm5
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
    call map_pages
    mov [counts], rax
    add rax, r12
    add rax, 63
    and rax, -64
    mov [layers], rax
    add rax, r13
    mov [layer_first], rax
    add rax, rbp
    mov [layer_bytes], rax
    add rax, rbp
    mov [layer_buffer], rax
    add rax, rbp
    mov [layer_filament], rax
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

    vmovsd xmm4, [hundred]
    vmovsd xmm5, [arg_infill]
    vucomisd xmm5, [tolerance]
    jbe .no_sparse
    vucomisd xmm5, [hundred]
    jae .no_sparse
    vdivsd xmm4, xmm4, xmm5
    cmp dword [pattern], 1
    jne .single
    vaddsd xmm4, xmm4, xmm4
.single:
    vminsd xmm4, xmm4, [bias_d]
    vroundsd xmm6, xmm4, xmm4, 8
    vmaxsd xmm6, xmm6, [one]
    vcvttsd2si eax, xmm6
    mov [sparse_step], eax
    cmp dword [pattern], 2
    je .wave
    vdivsd xmm7, xmm4, xmm6
    vmulsd xmm7, xmm7, xmm3
    jmp .spacing
.no_sparse:
    mov dword [sparse_step], 1 << 24
.wave:
    vmovapd xmm7, xmm3
.spacing:
    vmovsd [space_fill], xmm7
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
%include "src-avx2/levels.inc"
%else
%macro TRI_LEVELS 0
    vmovups zmm0{k1}{z}, [rsi]
    ROTATE zmm0
    vpermps zmm1, zmm27, zmm0
    vcvtps2pd ymm1, xmm1
    vfmadd213pd ymm1, ymm31, ymm30
    vbroadcastsd ymm2, [tolerance]
    vaddpd ymm1, ymm1, ymm2
    vroundpd ymm2, ymm1, 9
    vbroadcastsd ymm3, [one]
    vaddpd ymm2, ymm2, ymm3
    vcmppd k6, ymm1, [first_plane]{1to4}, GE
    vmaxpd ymm2{k6}{z}, ymm2, [one]{1to4}
    vcvttpd2dq xmm2, ymm2
%endmacro
%endif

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

phase_count:
%ifdef AVX2
    LEVEL_CONST
%else
    mov eax, 0x1FF
    kmovw k1, eax
    vbroadcastsd zmm31, [levels_per]
    vbroadcastsd zmm30, [level_shift]
    vmovdqu32 zmm27, [pick_z]
%endif
.claim:
    mov eax, 1
    lock xadd [count_chunk], eax
    cmp eax, [nchunks]
    jae .done
    mov edi, [count_stride]
    imul rdi, rax
    add rdi, [counts]
    CHUNK_RANGE
.triangle:
    TRI_LEVELS
    vpshufd xmm3, xmm2, 0x4E
    vpminsd xmm4, xmm2, xmm3
    vpmaxsd xmm5, xmm2, xmm3
    vpshufd xmm6, xmm4, 0xB1
    vpshufd xmm7, xmm5, 0xB1
    vpminsd xmm4, xmm4, xmm6
    vpmaxsd xmm5, xmm5, xmm7
    vmovd eax, xmm4
    vmovd ecx, xmm5
    inc dword [rdi + rax * 4]
    dec dword [rdi + rcx * 4]
    add rsi, 50
    dec edx
    jnz .triangle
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
    shl rax, 4
    lea rsi, [rax + (1 << 21) + 4096]
    call map_pages
    add rax, (1 << 21) - 1
    and rax, -(1 << 21)
    mov [segments], rax
    ret
.large:
    FAIL "panasm: the mesh has too many triangles for this layer height"

phase_cut:
%ifdef AVX2
    LEVEL_CONST
    vbroadcastsd ymm13, [units_per]
    vbroadcastf128 ymm12, [shift_xy]
    vpbroadcastd ymm10, [int_one]
%else
    mov eax, 0x1FF
    kmovw k1, eax
    vbroadcastsd zmm31, [levels_per]
    vbroadcastsd zmm30, [level_shift]
    vbroadcastsd zmm29, [units_per]
    vbroadcastf64x2 zmm28, [shift_xy]
    vmovdqu32 zmm27, [pick_z]
%endif
    mov rbx, [segments]
.claim:
    mov eax, 1
    lock xadd [cut_chunk], eax
    cmp eax, [nchunks]
    jae .done
    mov edi, [count_stride]
    imul rdi, rax
    add rdi, [counts]
    CHUNK_RANGE
    mov ebp, edx
.triangle:
    TRI_LEVELS
    vmovd eax, xmm2
    vpextrd ecx, xmm2, 1
    vpextrd edx, xmm2, 2
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    cmp eax, ecx
    setg r8b
    cmp ecx, edx
    setg r9b
    cmp eax, edx
    setg r10b
    lea r8d, [r8 + r9 * 2]
    lea r8d, [r8 + r10 * 4]
    lea r12d, [rax + rcx]
    add r12d, edx
    mov r9d, eax
    cmp ecx, eax
    cmovl r9d, ecx
    cmovg eax, ecx
    cmp edx, r9d
    cmovl r9d, edx
    cmp edx, eax
    cmovg eax, edx
    cmp r9d, eax
    je .next
    sub r12d, r9d
    sub r12d, eax
    shl r8d, 6
    lea r10, [cut_table]
    add r10, r8
%ifdef AVX2
%include "src-avx2/cut.inc"
%else
    vpmovzxbd zmm3, [r10]
    vpmovzxbd zmm4, [r10 + 16]
    vpermps zmm3, zmm3, zmm0
    vpermps zmm4, zmm4, zmm0
    vextractf64x4 ymm5, zmm3, 1
    vextractf64x4 ymm6, zmm4, 1
    vcvtps2pd zmm3, ymm3
    vcvtps2pd zmm5, ymm5
    vcvtps2pd zmm4, ymm4
    vcvtps2pd zmm6, ymm6
    vfmadd213pd zmm3, zmm29, zmm28
    vfmadd213pd zmm5, zmm29, zmm28
    vfmadd213pd zmm4, zmm31, zmm30
    vfmadd213pd zmm6, zmm31, zmm30
    vsubpd zmm5, zmm5, zmm3
    vsubpd zmm6, zmm6, zmm4
    vdivpd zmm5, zmm5, zmm6
%endif
    mov r11d, [r10 + 32]
    xor r11d, [flip]
    lea r10, [cut_order]
    shl r11d, 5
    add r10, r11
.plane:
%ifdef AVX2
    vcvtsi2sd xmm8, xmm14, r9d
    test r9d, r9d
    jnz .normal
    vmovsd xmm8, [first_plane]
.normal:
    vbroadcastsd ymm8, xmm8
    vsubpd ymm9, ymm8, ymm3
    vsubpd ymm8, ymm8, ymm6
    vfmadd213pd ymm9, ymm4, ymm2
    vfmadd213pd ymm8, ymm7, ymm5
    vcvtpd2dq xmm9, ymm9
    vcvtpd2dq xmm8, ymm8
    vinserti128 ymm9, ymm9, xmm8, 1
%else
    vcvtsi2sd xmm7, xmm30, r9d
    test r9d, r9d
    jnz .normal
    vmovsd xmm7, [first_plane]
.normal:
    vbroadcastsd zmm7, xmm7
    vsubpd zmm7, zmm7, zmm4
    vfmadd213pd zmm7, zmm5, zmm3
    vcvtpd2dq ymm7, zmm7
%endif
    xor ecx, ecx
    cmp r9d, r12d
    setge cl
    shl ecx, 4
    vmovdqu xmm8, [r10 + rcx]
%ifdef AVX2
    vpermd ymm8, ymm8, ymm9
%else
    vpermd ymm7, ymm8, ymm7
%endif
    mov ecx, [rdi + r9 * 4]
    lea edx, [rcx + 1]
    mov [rdi + r9 * 4], edx
    shl rcx, 4
%ifdef AVX2
    vmovdqu [rbx + rcx], xmm8
%else
    vmovdqu [rbx + rcx], xmm7
%endif
    inc r9d
    cmp r9d, eax
    jb .plane
.next:
    add rsi, 50
    dec ebp
    jnz .triangle
    jmp .claim
.done:
    ret
