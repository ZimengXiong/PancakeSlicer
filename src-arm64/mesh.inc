phase_bbox:
    add x16, x24, #plus_inf
    ld1r {v0.4s}, [x16]
    add x16, x24, #minus_inf
    ld1r {v2.4s}, [x16]
    movi v4.2d, #0
    movi v5.2d, #0
    movi v6.2d, #0
    movi v7.2d, #0
    ldr x0, [x25, #tris]
    ldr q24, [x0]
    movi v26.2d, #0
    movi v27.2d, #0
    ldr w12, [x25, #rot_s]
    cbz w12, Lphase_bbox_claim
    add x16, x25, #rot_s
    ld1r {v28.4s}, [x16]
    add x16, x25, #rot_c
    ld1r {v30.4s}, [x16]
    rev64 v14.4s, v24.4s
    add x16, x24, #rotate_flip
    ldr q29, [x16]
    eor v14.16b, v14.16b, v29.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v24.4s, v30.4s
    ins v24.d[0], v14.d[0]
Lphase_bbox_claim:
    mov w0, #2048
    add x16, x25, #next_tri
    ldaddal w0, w0, [x16]
    ldr w1, [x25, #ntri]
    subs w1, w1, w0
    b.ls Lphase_bbox_done
    mov w2, #2048
    cmp w1, w2
    csel w1, w2, w1, hi
    mov x14, #50
    mul x4, x0, x14
    ldr x13, [x25, #tris]
    add x4, x4, x13
Lphase_bbox_triangle:
    ldr q8, [x4]
    ldr q10, [x4, #12]
    ldr q29, [x4, #20]
    ext v12.16b, v29.16b, v29.16b, #4
    ins v12.s[3], v29.s[3]
    ldr w12, [x25, #rot_s]
    cbz w12, Lphase_bbox_bounds
    rev64 v14.4s, v8.4s
    add x16, x24, #rotate_flip
    ldr q29, [x16]
    eor v14.16b, v14.16b, v29.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v8.4s, v30.4s
    ins v8.d[0], v14.d[0]
    rev64 v14.4s, v10.4s
    add x16, x24, #rotate_flip
    ldr q29, [x16]
    eor v14.16b, v14.16b, v29.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v10.4s, v30.4s
    ins v10.d[0], v14.d[0]
    rev64 v14.4s, v12.4s
    add x16, x24, #rotate_flip
    ldr q29, [x16]
    eor v14.16b, v14.16b, v29.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v12.4s, v30.4s
    ins v12.d[0], v14.d[0]
Lphase_bbox_bounds:
    fminnm v0.4s, v8.4s, v0.4s
    fmaxnm v2.4s, v8.4s, v2.4s
    fminnm v0.4s, v10.4s, v0.4s
    fmaxnm v2.4s, v10.4s, v2.4s
    fminnm v0.4s, v12.4s, v0.4s
    fmaxnm v2.4s, v12.4s, v2.4s
    fmla v4.4s, v8.4s, v26.4s
    fmla v4.4s, v10.4s, v26.4s
    fmla v4.4s, v12.4s, v26.4s
    fsub v8.4s, v8.4s, v24.4s
    fsub v10.4s, v10.4s, v24.4s
    fsub v12.4s, v12.4s, v24.4s
    ext v14.16b, v10.16b, v10.16b, #4
    ins v14.s[2], v10.s[0]
    ins v14.s[3], v10.s[3]
    ext v16.16b, v12.16b, v12.16b, #8
    ins v16.s[1], v12.s[0]
    ins v16.s[2], v12.s[1]
    ins v16.s[3], v12.s[3]
    ext v18.16b, v10.16b, v10.16b, #8
    ins v18.s[1], v10.s[0]
    ins v18.s[2], v10.s[1]
    ins v18.s[3], v10.s[3]
    ext v20.16b, v12.16b, v12.16b, #4
    ins v20.s[2], v12.s[0]
    ins v20.s[3], v12.s[3]
    fmul v14.4s, v14.4s, v16.4s
    fmls v14.4s, v18.4s, v20.4s
    fmul v14.4s, v14.4s, v8.4s
    fcvtl2 v15.2d, v14.4s
    fcvtl v14.2d, v14.2s
    fadd v6.2d, v6.2d, v14.2d
    fadd v7.2d, v7.2d, v15.2d
    add x4, x4, #50
    subs w1, w1, #1
    b.ne Lphase_bbox_triangle
    b Lphase_bbox_claim
Lphase_bbox_done:
    add x16, x28, #TC.bbox_lo
    str q0, [x16]
    add x16, x28, #TC.bbox_hi
    str q2, [x16]
    fcmeq v4.4s, v4.4s, v4.4s
    not v4.16b, v4.16b
    xtn v29.4h, v4.4s
    xtn v29.8b, v29.8h
    fmov x12, d29
    and x12, x12, #0x0101010101010101
    mul x12, x12, x26
    lsr x0, x12, #56
    str w0, [x28, #TC.bad]
    mov v8.16b, v7.16b
    fadd d10, d6, d8
    zip2 v6.2d, v6.2d, v6.2d
    fadd d10, d10, d6
    str d10, [x28, #TC.volume]
    ret

plan_layers:
    add x16, x24, #plus_inf
    ld1r {v0.4s}, [x16]
    add x16, x24, #minus_inf
    ld1r {v2.4s}, [x16]
    movi v4.2d, #0
    movi v5.2d, #0
    mov w2, #0
    ldr w1, [x25, #nthreads]
    ldr x4, [x25, #arena]
    movz x0, #0x22e0, lsl #16
    movk x0, #0x1, lsl #32
Lplan_layers_reduce:
    add x16, x4, #TC.bbox_lo
    ldr q29, [x16]
    fminnm v0.4s, v0.4s, v29.4s
    add x16, x4, #TC.bbox_hi
    ldr q29, [x16]
    fmaxnm v2.4s, v2.4s, v29.4s
    ldr d29, [x4, #TC.volume]
    fadd d4, d4, d29
    ldr w13, [x4, #TC.bad]
    orr w2, w2, w13
    add x4, x4, x0
    subs w1, w1, #1
    b.ne Lplan_layers_reduce
    cbz w2, Lplan_layers_finite
    address x4, x25, loc178_message
    b die
Lplan_layers_finite:
    movi v6.2d, #0
    movi v7.2d, #0
    mov w0, #0
    fcmp d6, d4
    cset w0, gt
    str w0, [x25, #flip]
    fcvtl2 v1.2d, v0.4s
    fcvtl v0.2d, v0.2s
    fcvtl2 v3.2d, v2.4s
    fcvtl v2.2d, v2.2s
    add x16, x25, #arg_scale
    ld1r {v4.2d}, [x16]
    mov v5.16b, v4.16b
    fmul v6.2d, v0.2d, v4.2d
    fmul v7.2d, v1.2d, v5.2d
    fmul v8.2d, v2.2d, v4.2d
    fmul v9.2d, v3.2d, v5.2d
    fsub v10.2d, v8.2d, v6.2d
    fsub v11.2d, v9.2d, v7.2d
    add x16, x25, #model_size
    str q10, [x16]
    ldr d12, [x25, #bed_x]
    ldr d29, [x24, #tolerance]
    fadd d12, d12, d29
    fcmp d10, d12
    b.gt Lplan_layers_large
    zip2 v14.2d, v10.2d, v10.2d
    ldr d12, [x25, #bed_y]
    ldr d29, [x24, #tolerance]
    fadd d12, d12, d29
    fcmp d14, d12
    b.gt Lplan_layers_large
    fadd v12.2d, v6.2d, v8.2d
    ldr q29, [x24, #half]
    fmul v12.2d, v12.2d, v29.2d
    ldr q14, [x25, #bed_x]
    ldr q29, [x24, #half]
    fmul v14.2d, v14.2d, v29.2d
    fsub v14.2d, v14.2d, v12.2d
    ldr q29, [x24, #units]
    fmul v14.2d, v14.2d, v29.2d
    add x16, x25, #shift_xy
    str q14, [x16]
    ldr d12, [x25, #arg_scale]
    ldr d29, [x24, #units]
    fmul d14, d12, d29
    str d14, [x25, #units_per]
    ldr d29, [x25, #arg_height]
    fdiv d16, d12, d29
    str d16, [x25, #levels_per]
    mov v18.16b, v1.16b
    mov v20.16b, v3.16b
    fmul d18, d18, d16
    ldr d22, [x25, #arg_first]
    ldr d29, [x25, #arg_height]
    fdiv d22, d22, d29
    ldr d24, [x24, #one]
    fsub d22, d24, d22
    ldr d29, [x24, #half]
    fmul d24, d22, d29
    str d24, [x25, #first_plane]
    ldr d29, [x24, #half]
    fsub d22, d22, d29
    fsub d18, d22, d18
    str d18, [x25, #level_shift]
    fmadd d20, d16, d20, d18
    ldr d29, [x24, #tolerance]
    fadd d20, d20, d29
    ldr d29, [x25, #first_plane]
    fcmp d20, d29
    b.lt Lplan_layers_flat
    frintm d20, d20
    ldr d29, [x24, #one]
    fadd d20, d20, d29
    ldr d29, [x24, #one]
    fmaxnm d20, d20, d29
    fcvtzs w0, d20
    cmp w0, #1
    b.lt Lplan_layers_flat
    mov w13, #16384
    cmp w0, w13
    b.hi Lplan_layers_tall
    str w0, [x25, #nlayers]
    mov w1, w0
    sub w1, w1, #1
    ldr w13, [x25, #height_um]
    mul w1, w1, w13
    ldr w13, [x25, #first_um]
    add w1, w1, w13
    ldr w13, [x25, #z_limit]
    cmp w1, w13
    b.hi Lplan_layers_tall
    lsl w1, w0, #2
    add w1, w1, #191
    mov w13, #-64
    and w1, w1, w13
    str w1, [x25, #count_stride]
    ldr w0, [x25, #ntri]
    mov w2, #0
    mov w8, #384
    udiv w12, w0, w8
    msub w2, w12, w8, w0
    mov w0, w12
    add w0, w0, #1
    mov w2, #512
    cmp w0, w2
    csel w0, w2, w0, lo
    str w0, [x25, #chunk_size]
    mov w8, w0
    ldr w0, [x25, #ntri]
    add w0, w0, w8
    sub w0, w0, #1
    mov w2, #0
    udiv w12, w0, w8
    msub w2, w12, w8, w0
    mov w0, w12
    str w0, [x25, #nchunks]
    mul x1, x1, x0
    mov x21, x1
    ldr w0, [x25, #nlayers]
    mov w14, #136
    mul w0, w0, w14
    add x0, x0, #64
    mov x22, x0
    ldr w0, [x25, #nlayers]
    lsl x8, x0, #3
    add x8, x8, #128
    mov x20, x8
    add x4, x21, x22
    address x4, x4, 4096
    add x4, x4, x20, lsl #2
    invoke map_pages
    str x0, [x25, #counts]
    add x0, x0, x21
    add x0, x0, #63
    mov x13, #-64
    and x0, x0, x13
    str x0, [x25, #layers]
    add x0, x0, x22
    str x0, [x25, #layer_first]
    add x0, x0, x20
    str x0, [x25, #layer_bytes]
    add x0, x0, x20
    str x0, [x25, #layer_buffer]
    add x0, x0, x20
    str x0, [x25, #layer_filament]
    invoke plan_beads
    b plan_raster
Lplan_layers_large:
    address x4, x25, loc181_message
    b die
Lplan_layers_flat:
    address x4, x25, loc184_message
    b die
Lplan_layers_tall:
    address x4, x25, loc187_message
    b die

plan_beads:
    ldr d0, [x25, #arg_height]
    ldr d29, [x24, #thousand]
    fmul d2, d0, d29
    fcvtns w0, d2
    str w0, [x25, #height_um]
    ldr d29, [x24, #round_loss]
    fmul d2, d0, d29
    ldr d4, [x25, #width_outer]
    fsub d4, d4, d2
    ldr d6, [x25, #width_inner]
    fsub d6, d6, d2
    str d4, [x25, #space_outer]
    str d6, [x25, #space_inner]
    ldr d29, [x24, #units]
    fmul d18, d6, d29
    fcvtns w0, d18
    str w0, [x25, #rib_pitch]
    ldr d18, [x25, #width_inner]
    ldr d29, [x24, #units]
    fmul d18, d18, d29
    fcvtns w0, d18
    mov w14, #5
    mul w2, w0, w14
    lsr w2, w2, #3
    str w2, [x25, #rib_reach]
    mov w13, #10000
    add w0, w0, w13
    mov w2, #0
    mov w1, #20000
    udiv w12, w0, w1
    msub w2, w12, w1, w0
    mov w0, w12
    str w0, [x25, #rib_clearance]
    str d2, [x25, #cap_loss]
    ldr d29, [x25, #first_loss]
    fsub d18, d2, d29
    str d18, [x25, #first_spacing]
    ldr d8, [x25, #arg_infill]
    ldr d29, [x24, #hundred]
    fdiv d8, d8, d29
    ldr w12, [x25, #pattern]
    cmp w12, #1
    b.ne Lplan_beads_single
    ldr d29, [x24, #half]
    fmul d8, d8, d29
Lplan_beads_single:
    ldr d29, [x24, #fraction_scale]
    fmul d8, d8, d29
    fcvtns w0, d8
    str w0, [x25, #sparse_rate]
    mov v14.16b, v6.16b
    ldr d29, [x24, #units]
    fmul d18, d14, d29
    fcvtns w0, d18
    str w0, [x25, #axis_step]
    scvtf d18, w0
    str d18, [x25, #axis_step_d]
    ldr d20, [x24, #one]
    fdiv d20, d20, d18
    str d20, [x25, #axis_inverse]
    fadd d16, d14, d2
    ldr d29, [x24, #root2]
    fmul d18, d14, d29
    ldr d29, [x24, #units]
    fmul d18, d18, d29
    fcvtns w0, d18
    str w0, [x25, #line_step]
    scvtf d18, w0
    str d18, [x25, #line_step_d]
    ldr d20, [x24, #one]
    fdiv d20, d20, d18
    str d20, [x25, #line_inverse]
    add x5, x25, #role_width
    ldr d18, [x25, #width_outer]
    str d18, [x5]
    ldr d18, [x25, #width_inner]
    str d18, [x5, #8]
    str d18, [x5, #16]
    str d16, [x5, #24]
    str d16, [x5, #32]
    str d16, [x5, #40]
    str d18, [x5, #48]
    str d16, [x5, #56]
    str d16, [x5, #120]
    str d18, [x5, #64]
    str d18, [x5, #96]
    str d18, [x5, #88]
    str d18, [x5, #72]
    str d18, [x5, #80]
    ldr d20, [x25, #brim]
    ldr d29, [x25, #first_loss]
    fsub d22, d18, d29
    fdiv d20, d20, d22
    fcvtns w0, d20
    str w0, [x25, #brim_count]
    ldr d29, [x24, #per_filament]
    fmul d18, d0, d29
    str d18, [x25, #flow_per_width]
    ldr d22, [x24, #half]
    ldr d29, [x25, #width_outer]
    fmul d18, d22, d29
    str d18, [x25, #step_first]
    fadd d18, d4, d6
    fmul d18, d18, d22
    str d18, [x25, #step_second]
    fadd d18, d6, d14
    fmul d18, d18, d22
    ldr d24, [x25, #width_inner]
    ldr d29, [x24, #wall_overlap]
    fmul d24, d24, d29
    fsub d18, d18, d24
    str d18, [x25, #step_fill]
    ret

phase_count:
    add x16, x25, #levels_per
    ld1r {v30.2d}, [x16]
    mov v31.16b, v30.16b
    add x16, x25, #level_shift
    ld1r {v28.2d}, [x16]
    mov v29.16b, v28.16b
    add x16, x24, #pick_z
    ldp q22, q23, [x16]
Lphase_count_claim:
    mov w0, #1
    add x16, x25, #count_chunk
    ldaddal w0, w0, [x16]
    ldr w13, [x25, #nchunks]
    cmp w0, w13
    b.hs Lphase_count_done
    ldr w5, [x25, #count_stride]
    mul x5, x5, x0
    ldr x13, [x25, #counts]
    add x5, x5, x13
    ldr w1, [x25, #chunk_size]
    mul x1, x1, x0
    ldr w2, [x25, #ntri]
    sub w2, w2, w1
    ldr w0, [x25, #chunk_size]
    cmp w2, w0
    csel w2, w0, w2, hi
    mov x14, #50
    mul x4, x1, x14
    ldr x13, [x25, #tris]
    add x4, x4, x13
Lphase_count_triangle:
    add x16, x4, #4
    ldp q0, q1, [x16]
    dup v2.4s, v0.s[1]
    ins v2.s[1], v1.s[0]
    ins v2.s[2], v1.s[3]
    ins v2.s[3], v1.s[3]
    fcvtl2 v3.2d, v2.4s
    fcvtl v2.2d, v2.2s
    mov v16.16b, v28.16b
    fmla v16.2d, v2.2d, v30.2d
    mov v2.16b, v16.16b
    mov v16.16b, v29.16b
    fmla v16.2d, v3.2d, v31.2d
    mov v3.16b, v16.16b
    add x16, x24, #tolerance
    ld1r {v4.2d}, [x16]
    mov v5.16b, v4.16b
    fadd v2.2d, v2.2d, v4.2d
    fadd v3.2d, v3.2d, v5.2d
    frintm v4.2d, v2.2d
    frintm v5.2d, v3.2d
    add x16, x24, #one
    ld1r {v6.2d}, [x16]
    mov v7.16b, v6.16b
    fadd v4.2d, v4.2d, v6.2d
    fadd v5.2d, v5.2d, v7.2d
    add x16, x25, #first_plane
    ld1r {v6.2d}, [x16]
    mov v7.16b, v6.16b
    fcmge v6.2d, v2.2d, v6.2d
    fcmge v7.2d, v3.2d, v7.2d
    add x16, x24, #one
    ld1r {v8.2d}, [x16]
    mov v9.16b, v8.16b
    fmaxnm v4.2d, v4.2d, v8.2d
    fmaxnm v5.2d, v5.2d, v9.2d
    and v4.16b, v4.16b, v6.16b
    and v5.16b, v5.16b, v7.16b
    fcvtzs v4.2d, v4.2d
    xtn v4.2s, v4.2d
    fcvtzs v5.2d, v5.2d
    xtn2 v4.4s, v5.2d
    ext v6.16b, v4.16b, v4.16b, #8
    smin v8.4s, v4.4s, v6.4s
    smax v10.4s, v4.4s, v6.4s
    rev64 v12.4s, v8.4s
    rev64 v14.4s, v10.4s
    smin v8.4s, v8.4s, v12.4s
    smax v10.4s, v10.4s, v14.4s
    fmov w0, s8
    fmov w1, s10
    ldr w12, [x5, x0, lsl #2]
    add w12, w12, #1
    str w12, [x5, x0, lsl #2]
    ldr w12, [x5, x1, lsl #2]
    sub w12, w12, #1
    str w12, [x5, x1, lsl #2]
    add x4, x4, #50
    subs w2, w2, #1
    b.ne Lphase_count_triangle
    mov w0, #0
    mov w1, #0
    ldr w2, [x25, #nlayers]
Lphase_count_prefix:
    ldr w13, [x5, x1, lsl #2]
    add w0, w0, w13
    str w0, [x5, x1, lsl #2]
    add w1, w1, #1
    cmp w1, w2
    b.lo Lphase_count_prefix
    b Lphase_count_claim
Lphase_count_done:
    ret

plan_segments:
    ldr x8, [x25, #layer_first]
    ldr w9, [x25, #count_stride]
    ldr w10, [x25, #nlayers]
    mov w1, #0
    mov w19, #0
Lplan_segments_block:
    ldr x5, [x25, #counts]
    add x5, x5, x1, lsl #2
    movi v0.2d, #0
    movi v1.2d, #0
    ldr w2, [x25, #nchunks]
Lplan_segments_total:
    ldp q28, q29, [x5]
    add v0.4s, v0.4s, v28.4s
    add v1.4s, v1.4s, v29.4s
    add x5, x5, x9
    subs w2, w2, #1
    b.ne Lplan_segments_total
    address x16, x28, SCRATCH
    stp q0, q1, [x16]
    mov w2, #0
Lplan_segments_start:
    add w0, w1, w2
    cmp w0, w10
    b.hi Lplan_segments_started
    str x19, [x8, x0, lsl #3]
    add x16, x28, x2, lsl #2
    address x16, x16, 78464
    ldr w4, [x16]
    add x16, x28, x2, lsl #2
    address x16, x16, 78464
    str w19, [x16]
    add x19, x19, x4
    add w2, w2, #1
    cmp w2, #8
    b.lo Lplan_segments_start
Lplan_segments_started:
    address x16, x28, SCRATCH
    ldp q0, q1, [x16]
    ldr x5, [x25, #counts]
    add x5, x5, x1, lsl #2
    ldr w2, [x25, #nchunks]
Lplan_segments_running:
    ldp q2, q3, [x5]
    stp q0, q1, [x5]
    add v0.4s, v0.4s, v2.4s
    add v1.4s, v1.4s, v3.4s
    add x5, x5, x9
    subs w2, w2, #1
    b.ne Lplan_segments_running
    add w1, w1, #8
    cmp w1, w10
    b.ls Lplan_segments_block
    ldr x0, [x8, x10, lsl #3]
    movz x1, #0xf000, lsl #16
    cmp x0, x1
    b.hi Lplan_segments_large
    lsl x0, x0, #4
    address x4, x0, 2101248
    invoke map_pages
    movz x13, #0xffff, lsl #0
    movk x13, #0x1f, lsl #16
    add x0, x0, x13
    movz x13, #0xffe0, lsl #16
    movk x13, #0xffff, lsl #32
    movk x13, #0xffff, lsl #48
    and x0, x0, x13
    str x0, [x25, #segments]
    ret
Lplan_segments_large:
    address x4, x25, loc194_message
    b die

phase_cut:
    add x16, x25, #levels_per
    ld1r {v30.2d}, [x16]
    mov v31.16b, v30.16b
    add x16, x25, #level_shift
    ld1r {v28.2d}, [x16]
    mov v29.16b, v28.16b
    add x16, x24, #pick_z
    ldp q22, q23, [x16]
    add x16, x25, #units_per
    ld1r {v26.2d}, [x16]
    mov v27.16b, v26.16b
    add x16, x25, #shift_xy
    ldr q24, [x16]
    mov v25.16b, v24.16b
    add x16, x24, #int_one
    ld1r {v20.4s}, [x16]
    mov v21.16b, v20.16b
    ldr x19, [x25, #segments]
Lphase_cut_claim:
    mov w0, #1
    add x16, x25, #cut_chunk
    ldaddal w0, w0, [x16]
    ldr w13, [x25, #nchunks]
    cmp w0, w13
    b.hs Lphase_cut_done
    ldr w5, [x25, #count_stride]
    mul x5, x5, x0
    ldr x13, [x25, #counts]
    add x5, x5, x13
    ldr w1, [x25, #chunk_size]
    mul x1, x1, x0
    ldr w2, [x25, #ntri]
    sub w2, w2, w1
    ldr w0, [x25, #chunk_size]
    cmp w2, w0
    csel w2, w0, w2, hi
    mov x14, #50
    mul x4, x1, x14
    ldr x13, [x25, #tris]
    add x4, x4, x13
    mov w20, w2
Lphase_cut_triangle:
    add x16, x4, #4
    ldp q0, q1, [x16]
    dup v2.4s, v0.s[1]
    ins v2.s[1], v1.s[0]
    ins v2.s[2], v1.s[3]
    ins v2.s[3], v1.s[3]
    fcvtl2 v3.2d, v2.4s
    fcvtl v2.2d, v2.2s
    mov v8.16b, v28.16b
    fmla v8.2d, v2.2d, v30.2d
    mov v2.16b, v8.16b
    mov v8.16b, v29.16b
    fmla v8.2d, v3.2d, v31.2d
    mov v3.16b, v8.16b
    add x16, x24, #tolerance
    ld1r {v4.2d}, [x16]
    mov v5.16b, v4.16b
    fadd v2.2d, v2.2d, v4.2d
    fadd v3.2d, v3.2d, v5.2d
    frintm v4.2d, v2.2d
    frintm v5.2d, v3.2d
    add x16, x24, #one
    ld1r {v6.2d}, [x16]
    mov v7.16b, v6.16b
    fadd v4.2d, v4.2d, v6.2d
    fadd v5.2d, v5.2d, v7.2d
    add x16, x25, #first_plane
    ld1r {v6.2d}, [x16]
    mov v7.16b, v6.16b
    fcmge v6.2d, v2.2d, v6.2d
    fcmge v7.2d, v3.2d, v7.2d
    add x16, x24, #one
    ld1r {v8.2d}, [x16]
    mov v9.16b, v8.16b
    fmaxnm v4.2d, v4.2d, v8.2d
    fmaxnm v5.2d, v5.2d, v9.2d
    and v4.16b, v4.16b, v6.16b
    and v5.16b, v5.16b, v7.16b
    fcvtzs v4.2d, v4.2d
    xtn v4.2s, v4.2d
    fcvtzs v5.2d, v5.2d
    xtn2 v4.4s, v5.2d
    fmov w0, s4
    umov w1, v4.s[1]
    umov w2, v4.s[2]
    mov w8, #0
    mov w9, #0
    mov w10, #0
    cmp w0, w1
    cset w8, gt
    cmp w1, w2
    cset w9, gt
    cmp w0, w2
    cset w10, gt
    add w8, w8, w9, lsl #1
    add w8, w8, w10, lsl #2
    add w21, w0, w1
    add w21, w21, w2
    mov w9, w0
    cmp w1, w0
    csel w9, w1, w9, lt
    csel w0, w1, w0, gt
    cmp w2, w9
    csel w9, w2, w9, lt
    cmp w2, w0
    csel w0, w2, w0, gt
    cmp w9, w0
    b.eq Lphase_cut_next
    sub w21, w21, w9
    sub w21, w21, w0
    mov w13, #36
    mul w8, w8, w13
    add x10, x24, #cut_table
    add x10, x10, x8
    ldp q2, q3, [x4]
    ldr w12, [x25, #rot_s]
    cbz w12, Lphase_cut_unrotated
    add x16, x24, #rotate_idx
    ldp q16, q17, [x16]
    rev64 v16.4s, v2.4s
    rev64 v17.4s, v3.4s
    ins v16.s[3], v3.s[0]
    ins v17.s[0], v2.s[3]
    add x16, x24, #rotate_flip
    ldp q8, q9, [x16]
    eor v16.16b, v16.16b, v8.16b
    eor v17.16b, v17.16b, v9.16b
    add x16, x25, #rot_s
    ld1r {v18.4s}, [x16]
    mov v19.16b, v18.16b
    fmul v16.4s, v16.4s, v18.4s
    fmul v17.4s, v17.4s, v19.4s
    add x16, x25, #rot_c
    ld1r {v18.4s}, [x16]
    mov v19.16b, v18.16b
    fmla v16.4s, v2.4s, v18.4s
    fmla v17.4s, v3.4s, v19.4s
    ins v2.d[0], v16.d[0]
    ins v2.s[3], v16.s[3]
    ins v3.s[0], v17.s[0]
    ins v3.d[1], v17.d[1]
Lphase_cut_unrotated:
    ldr s18, [x10]
    add x16, x10, #8
    ld1 {v18.s}[1], [x16]
    uxtl v18.8h, v18.8b
    uxtl2 v19.4s, v18.8h
    uxtl v18.4s, v18.4h
    mov w12, #0x100
    movk w12, #0x302, lsl #16
    dup v16.4s, w12
    movi v17.4s, #1
    mov w12, #0x04040404
    dup v17.4s, w12
    mul v18.4s, v18.4s, v17.4s
    add v18.4s, v18.4s, v16.4s
    tbl v18.16b, {v2.16b, v3.16b}, v18.16b
    mul v19.4s, v19.4s, v17.4s
    add v19.4s, v19.4s, v16.4s
    tbl v19.16b, {v2.16b, v3.16b}, v19.16b
    fcvtl2 v5.2d, v18.4s
    fcvtl v4.2d, v18.2s
    mov v18.16b, v19.16b
    fcvtl2 v19.2d, v18.4s
    fcvtl v18.2d, v18.2s
    mov v16.16b, v24.16b
    fmla v16.2d, v4.2d, v26.2d
    mov v4.16b, v16.16b
    mov v16.16b, v25.16b
    fmla v16.2d, v5.2d, v27.2d
    mov v5.16b, v16.16b
    mov v16.16b, v24.16b
    fmla v16.2d, v18.2d, v26.2d
    mov v18.16b, v16.16b
    mov v16.16b, v25.16b
    fmla v16.2d, v19.2d, v27.2d
    mov v19.16b, v16.16b
    fsub v8.2d, v18.2d, v4.2d
    fsub v9.2d, v19.2d, v5.2d
    ldr s18, [x10, #16]
    add x16, x10, #24
    ld1 {v18.s}[1], [x16]
    uxtl v18.8h, v18.8b
    uxtl2 v19.4s, v18.8h
    uxtl v18.4s, v18.4h
    sub v18.4s, v18.4s, v20.4s
    sub v19.4s, v19.4s, v21.4s
    mov w12, #0x100
    movk w12, #0x302, lsl #16
    dup v16.4s, w12
    movi v17.4s, #1
    mov w12, #0x04040404
    dup v17.4s, w12
    mul v18.4s, v18.4s, v17.4s
    add v18.4s, v18.4s, v16.4s
    tbl v18.16b, {v0.16b, v1.16b}, v18.16b
    mul v19.4s, v19.4s, v17.4s
    add v19.4s, v19.4s, v16.4s
    tbl v19.16b, {v0.16b, v1.16b}, v19.16b
    fcvtl2 v7.2d, v18.4s
    fcvtl v6.2d, v18.2s
    mov v18.16b, v19.16b
    fcvtl2 v19.2d, v18.4s
    fcvtl v18.2d, v18.2s
    mov v16.16b, v28.16b
    fmla v16.2d, v6.2d, v30.2d
    mov v6.16b, v16.16b
    mov v16.16b, v29.16b
    fmla v16.2d, v7.2d, v31.2d
    mov v7.16b, v16.16b
    mov v16.16b, v28.16b
    fmla v16.2d, v18.2d, v30.2d
    mov v18.16b, v16.16b
    mov v16.16b, v29.16b
    fmla v16.2d, v19.2d, v31.2d
    mov v19.16b, v16.16b
    fsub v18.2d, v18.2d, v6.2d
    fsub v19.2d, v19.2d, v7.2d
    fdiv v8.2d, v8.2d, v18.2d
    fdiv v9.2d, v9.2d, v19.2d
    ldr s18, [x10, #4]
    add x16, x10, #12
    ld1 {v18.s}[1], [x16]
    uxtl v18.8h, v18.8b
    uxtl2 v19.4s, v18.8h
    uxtl v18.4s, v18.4h
    mov w12, #0x100
    movk w12, #0x302, lsl #16
    dup v16.4s, w12
    movi v17.4s, #1
    mov w12, #0x04040404
    dup v17.4s, w12
    mul v18.4s, v18.4s, v17.4s
    add v18.4s, v18.4s, v16.4s
    tbl v18.16b, {v2.16b, v3.16b}, v18.16b
    mul v19.4s, v19.4s, v17.4s
    add v19.4s, v19.4s, v16.4s
    tbl v19.16b, {v2.16b, v3.16b}, v19.16b
    fcvtl2 v11.2d, v18.4s
    fcvtl v10.2d, v18.2s
    mov v18.16b, v19.16b
    fcvtl2 v19.2d, v18.4s
    fcvtl v18.2d, v18.2s
    mov v16.16b, v24.16b
    fmla v16.2d, v10.2d, v26.2d
    mov v10.16b, v16.16b
    mov v16.16b, v25.16b
    fmla v16.2d, v11.2d, v27.2d
    mov v11.16b, v16.16b
    mov v16.16b, v24.16b
    fmla v16.2d, v18.2d, v26.2d
    mov v18.16b, v16.16b
    mov v16.16b, v25.16b
    fmla v16.2d, v19.2d, v27.2d
    mov v19.16b, v16.16b
    fsub v14.2d, v18.2d, v10.2d
    fsub v15.2d, v19.2d, v11.2d
    ldr s18, [x10, #20]
    add x16, x10, #28
    ld1 {v18.s}[1], [x16]
    uxtl v18.8h, v18.8b
    uxtl2 v19.4s, v18.8h
    uxtl v18.4s, v18.4h
    sub v18.4s, v18.4s, v20.4s
    sub v19.4s, v19.4s, v21.4s
    mov w12, #0x100
    movk w12, #0x302, lsl #16
    dup v16.4s, w12
    movi v17.4s, #1
    mov w12, #0x04040404
    dup v17.4s, w12
    mul v18.4s, v18.4s, v17.4s
    add v18.4s, v18.4s, v16.4s
    tbl v18.16b, {v0.16b, v1.16b}, v18.16b
    mul v19.4s, v19.4s, v17.4s
    add v19.4s, v19.4s, v16.4s
    tbl v19.16b, {v0.16b, v1.16b}, v19.16b
    fcvtl2 v13.2d, v18.4s
    fcvtl v12.2d, v18.2s
    mov v18.16b, v19.16b
    fcvtl2 v19.2d, v18.4s
    fcvtl v18.2d, v18.2s
    mov v16.16b, v28.16b
    fmla v16.2d, v12.2d, v30.2d
    mov v12.16b, v16.16b
    mov v16.16b, v29.16b
    fmla v16.2d, v13.2d, v31.2d
    mov v13.16b, v16.16b
    mov v16.16b, v28.16b
    fmla v16.2d, v18.2d, v30.2d
    mov v18.16b, v16.16b
    mov v16.16b, v29.16b
    fmla v16.2d, v19.2d, v31.2d
    mov v19.16b, v16.16b
    fsub v18.2d, v18.2d, v12.2d
    fsub v19.2d, v19.2d, v13.2d
    fdiv v14.2d, v14.2d, v18.2d
    fdiv v15.2d, v15.2d, v19.2d
    ldr w11, [x10, #32]
    ldr w13, [x25, #flip]
    eor w11, w11, w13
    add x10, x24, #cut_order
    lsl w11, w11, #5
    add x10, x10, x11
Lphase_cut_plane:
    scvtf d16, w9
    cbnz w9, Lphase_cut_normal
    ldr d16, [x25, #first_plane]
Lphase_cut_normal:
    dup v16.2d, v16.d[0]
    mov v17.16b, v16.16b
    fsub v18.2d, v16.2d, v6.2d
    fsub v19.2d, v17.2d, v7.2d
    fsub v16.2d, v16.2d, v12.2d
    fsub v17.2d, v17.2d, v13.2d
    mov v0.16b, v4.16b
    fmla v0.2d, v18.2d, v8.2d
    mov v18.16b, v0.16b
    mov v0.16b, v5.16b
    fmla v0.2d, v19.2d, v9.2d
    mov v19.16b, v0.16b
    mov v0.16b, v10.16b
    fmla v0.2d, v16.2d, v14.2d
    mov v16.16b, v0.16b
    mov v0.16b, v11.16b
    fmla v0.2d, v17.2d, v15.2d
    mov v17.16b, v0.16b
    fcvtns v18.2d, v18.2d
    xtn v18.2s, v18.2d
    fcvtns v19.2d, v19.2d
    xtn2 v18.4s, v19.2d
    fcvtns v16.2d, v16.2d
    xtn v16.2s, v16.2d
    fcvtns v17.2d, v17.2d
    xtn2 v16.4s, v17.2d
    mov v19.16b, v16.16b
    cmp w9, w21
    cset w1, ge
    lsl w1, w1, #4
    ldr q16, [x10, x1]
    mov w12, #0x100
    movk w12, #0x302, lsl #16
    dup v0.4s, w12
    movi v1.4s, #1
    mov w12, #0x04040404
    dup v1.4s, w12
    mul v16.4s, v16.4s, v1.4s
    add v16.4s, v16.4s, v0.4s
    tbl v16.16b, {v18.16b, v19.16b}, v16.16b
    ldr w1, [x5, x9, lsl #2]
    add w2, w1, #1
    str w2, [x5, x9, lsl #2]
    lsl x1, x1, #4
    str q16, [x19, x1]
    add w9, w9, #1
    cmp w9, w0
    b.lo Lphase_cut_plane
Lphase_cut_next:
    add x4, x4, #50
    subs w20, w20, #1
    b.ne Lphase_cut_triangle
    b Lphase_cut_claim
Lphase_cut_done:
    ret
