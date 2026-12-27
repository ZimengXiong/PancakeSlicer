phase_bbox:
    add x16, x24, #plus_inf
    ld1r {v0.4s}, [x16]
    mov v1.16b, v0.16b
    add x16, x24, #minus_inf
    ld1r {v2.4s}, [x16]
    mov v3.16b, v2.16b
    movi v6.2d, #0
    movi v7.2d, #0
    adrp x16, Lbbox_perm_v2@PAGE
    add x16, x16, Lbbox_perm_v2@PAGEOFF
    ldp q25, q26, [x16]
    ldr q27, [x16, #32]
    ldr x15, [x25, #tris]
    ldr w11, [x25, #rot_s]
    cbz w11, Lphase_bbox_claim
    add x16, x25, #rot_s
    ld1r {v28.4s}, [x16]
    add x16, x25, #rot_c
    ld1r {v30.4s}, [x16]
    add x16, x24, #rotate_flip
    ldr q23, [x16]
Lphase_bbox_claim:
    mov w0, #2048
    ldaddal w0, w0, [x25]
    ldr w1, [x25, #ntri]
    subs w1, w1, w0
    b.ls Lphase_bbox_done
    mov w2, #2048
    cmp w1, w2
    csel w1, w2, w1, hi
    ldr w2, [x28, #TC.seen]
    cbnz w2, Lphase_bbox_anchored
    ldr q24, [x15]
    cbz w11, Lphase_bbox_anchored
    rev64 v14.4s, v24.4s
    eor v14.16b, v14.16b, v23.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v24.4s, v30.4s
    ins v24.d[0], v14.d[0]
Lphase_bbox_anchored:
    add w2, w2, w1
    str w2, [x28, #TC.seen]
    mov x14, #50
    umaddl x4, w0, w14, x15
    cbnz w11, Lphase_bbox_rot
    cmp w1, #2
    b.lo Lphase_bbox_tri1
Lphase_bbox_tri2:
    ldr q8, [x4]
    ldr q10, [x4, #12]
    ldr q12, [x4, #20]
    tbl v12.16b, {v12.16b}, v25.16b
    fmin v14.4s, v8.4s, v10.4s
    fmax v16.4s, v8.4s, v10.4s
    fmin v14.4s, v14.4s, v12.4s
    fmax v16.4s, v16.4s, v12.4s
    fmin v0.4s, v0.4s, v14.4s
    fmax v2.4s, v2.4s, v16.4s
    fsub v8.4s, v8.4s, v24.4s
    fsub v10.4s, v10.4s, v24.4s
    fsub v12.4s, v12.4s, v24.4s
    tbl v14.16b, {v10.16b}, v26.16b
    tbl v16.16b, {v12.16b}, v27.16b
    tbl v18.16b, {v10.16b}, v27.16b
    tbl v20.16b, {v12.16b}, v26.16b
    fmul v14.4s, v14.4s, v16.4s
    fmls v14.4s, v18.4s, v20.4s
    fmul v14.4s, v14.4s, v8.4s
    fcvtl2 v15.2d, v14.4s
    fcvtl v14.2d, v14.2s
    fadd v6.2d, v6.2d, v14.2d
    fadd v7.2d, v7.2d, v15.2d
    ldr q8, [x4, #50]
    ldr q10, [x4, #62]
    ldr q12, [x4, #70]
    tbl v12.16b, {v12.16b}, v25.16b
    fmin v14.4s, v8.4s, v10.4s
    fmax v16.4s, v8.4s, v10.4s
    fmin v14.4s, v14.4s, v12.4s
    fmax v16.4s, v16.4s, v12.4s
    fmin v1.4s, v1.4s, v14.4s
    fmax v3.4s, v3.4s, v16.4s
    fsub v8.4s, v8.4s, v24.4s
    fsub v10.4s, v10.4s, v24.4s
    fsub v12.4s, v12.4s, v24.4s
    tbl v14.16b, {v10.16b}, v26.16b
    tbl v16.16b, {v12.16b}, v27.16b
    tbl v18.16b, {v10.16b}, v27.16b
    tbl v20.16b, {v12.16b}, v26.16b
    fmul v14.4s, v14.4s, v16.4s
    fmls v14.4s, v18.4s, v20.4s
    fmul v14.4s, v14.4s, v8.4s
    fcvtl2 v15.2d, v14.4s
    fcvtl v14.2d, v14.2s
    fadd v6.2d, v6.2d, v14.2d
    fadd v7.2d, v7.2d, v15.2d
    add x4, x4, #100
    sub w1, w1, #2
    cmp w1, #2
    b.hs Lphase_bbox_tri2
    cbz w1, Lphase_bbox_claim
Lphase_bbox_tri1:
    ldr q8, [x4]
    ldr q10, [x4, #12]
    ldr q12, [x4, #20]
    tbl v12.16b, {v12.16b}, v25.16b
    fmin v14.4s, v8.4s, v10.4s
    fmax v16.4s, v8.4s, v10.4s
    fmin v14.4s, v14.4s, v12.4s
    fmax v16.4s, v16.4s, v12.4s
    fmin v0.4s, v0.4s, v14.4s
    fmax v2.4s, v2.4s, v16.4s
    fsub v8.4s, v8.4s, v24.4s
    fsub v10.4s, v10.4s, v24.4s
    fsub v12.4s, v12.4s, v24.4s
    tbl v14.16b, {v10.16b}, v26.16b
    tbl v16.16b, {v12.16b}, v27.16b
    tbl v18.16b, {v10.16b}, v27.16b
    tbl v20.16b, {v12.16b}, v26.16b
    fmul v14.4s, v14.4s, v16.4s
    fmls v14.4s, v18.4s, v20.4s
    fmul v14.4s, v14.4s, v8.4s
    fcvtl2 v15.2d, v14.4s
    fcvtl v14.2d, v14.2s
    fadd v6.2d, v6.2d, v14.2d
    fadd v7.2d, v7.2d, v15.2d
    b Lphase_bbox_claim
Lphase_bbox_rot:
    ldr q8, [x4]
    ldr q10, [x4, #12]
    ldr q12, [x4, #20]
    tbl v12.16b, {v12.16b}, v25.16b
    rev64 v14.4s, v8.4s
    eor v14.16b, v14.16b, v23.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v8.4s, v30.4s
    ins v8.d[0], v14.d[0]
    rev64 v14.4s, v10.4s
    eor v14.16b, v14.16b, v23.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v10.4s, v30.4s
    ins v10.d[0], v14.d[0]
    rev64 v14.4s, v12.4s
    eor v14.16b, v14.16b, v23.16b
    fmul v14.4s, v14.4s, v28.4s
    fmla v14.4s, v12.4s, v30.4s
    ins v12.d[0], v14.d[0]
    fmin v14.4s, v8.4s, v10.4s
    fmax v16.4s, v8.4s, v10.4s
    fmin v14.4s, v14.4s, v12.4s
    fmax v16.4s, v16.4s, v12.4s
    fmin v0.4s, v0.4s, v14.4s
    fmax v2.4s, v2.4s, v16.4s
    fsub v8.4s, v8.4s, v24.4s
    fsub v10.4s, v10.4s, v24.4s
    fsub v12.4s, v12.4s, v24.4s
    tbl v14.16b, {v10.16b}, v26.16b
    tbl v16.16b, {v12.16b}, v27.16b
    tbl v18.16b, {v10.16b}, v27.16b
    tbl v20.16b, {v12.16b}, v26.16b
    fmul v14.4s, v14.4s, v16.4s
    fmls v14.4s, v18.4s, v20.4s
    fmul v14.4s, v14.4s, v8.4s
    fcvtl2 v15.2d, v14.4s
    fcvtl v14.2d, v14.2s
    fadd v6.2d, v6.2d, v14.2d
    fadd v7.2d, v7.2d, v15.2d
    add x4, x4, #50
    subs w1, w1, #1
    b.ne Lphase_bbox_rot
    b Lphase_bbox_claim
Lphase_bbox_done:
    fmin v0.4s, v0.4s, v1.4s
    fmax v2.4s, v2.4s, v3.4s
    add x16, x28, #TC.bbox_lo
    str q0, [x16]
    add x16, x28, #TC.bbox_hi
    str q2, [x16]
    fsub v4.4s, v0.4s, v0.4s
    fsub v5.4s, v2.4s, v2.4s
    fadd v4.4s, v4.4s, v5.4s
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

.macro compare_vertex a, b, miss
    ldr x0, [x4, #\a]
    ldr x1, [x3, #\b]
    cmp x0, x1
    b.ne \miss
    ldr w0, [x4, #(\a + 8)]
    ldr w1, [x3, #(\b + 8)]
    cmp w0, w1
    b.ne \miss
.endm

check_opposites:
    ldr w4, [x25, #ntri]
    lsl x4, x4, #3
    invoke map_pages
    mov x8, x0
    ldr w11, [x25, #ntri]
    add x9, x8, x11, lsl #2
    sub x9, x9, #4
    ldr x12, [x25, #tris]
    mov x4, x12
    mov w10, #0
    mov w13, #0
    mov x14, #50
    movz x15, #0x7c15
    movk x15, #0x7f4a, lsl #16
    movk x15, #0x79b9, lsl #32
    movk x15, #0x9e37, lsl #48
Lopposites_next:
    add w10, w10, #1
    ldr x0, [x4]
    ldr x1, [x4, #12]
    eor x0, x0, x1
    ldr x1, [x4, #24]
    eor x0, x0, x1
    ldr w1, [x4, #8]
    ldr w2, [x4, #20]
    eor w1, w1, w2
    ldr w2, [x4, #32]
    eor w1, w1, w2
    eor x0, x0, x1
    mul x0, x0, x15
    lsr x0, x0, #32
    mul x0, x0, x11
    lsr x0, x0, #32
    add x5, x8, x0, lsl #2
Lopposites_probe:
    ldr w2, [x5]
    cbz w2, Lopposites_insert
    sub w3, w2, #1
    umaddl x3, w3, w14, x12
    compare_vertex 0, 0, Lopposites_turn1
    compare_vertex 12, 24, Lopposites_turn1
    compare_vertex 24, 12, Lopposites_turn1
    b Lopposites_pair
Lopposites_turn1:
    compare_vertex 0, 12, Lopposites_turn2
    compare_vertex 12, 0, Lopposites_turn2
    compare_vertex 24, 24, Lopposites_turn2
    b Lopposites_pair
Lopposites_turn2:
    compare_vertex 0, 24, Lopposites_miss
    compare_vertex 12, 12, Lopposites_miss
    compare_vertex 24, 0, Lopposites_miss
    b Lopposites_pair
Lopposites_miss:
    add x5, x9, x2, lsl #2
    b Lopposites_probe
Lopposites_insert:
    str w10, [x5]
    add w13, w13, #1
    b Lopposites_advance
Lopposites_pair:
    ldr w0, [x9, x2, lsl #2]
    str w0, [x5]
    sub w13, w13, #1
Lopposites_advance:
    add x4, x4, #50
    cmp w10, w11
    b.lo Lopposites_next
    cbnz w13, Lopposites_done
    adrp x4, Lopposites_error@PAGE
    add x4, x4, Lopposites_error@PAGEOFF
    b die
Lopposites_done:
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
    mov x0, #THREAD_BYTES
Lplan_layers_reduce:
    ldr w13, [x4, #TC.seen]
    cbz w13, Lplan_layers_unseen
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
Lplan_layers_unseen:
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
    ldr w12, [x25, #ntri]
    tbnz w12, #0, Lplan_layers_oriented
    fsub v6.4s, v2.4s, v0.4s
    fcvtl2 v7.2d, v6.4s
    fcvtl v6.2d, v6.2s
    dup d8, v6.d[1]
    fmul d6, d6, d8
    fmul d6, d6, d7
    ldr d7, [x24, #sample_inv]
    fmul d6, d6, d7
    fabs d4, d4
    fcmp d4, d6
    b.gt Lplan_layers_oriented
    stp q0, q2, [sp, #-32]!
    invoke check_opposites
    ldp q0, q2, [sp], #32
Lplan_layers_oriented:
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
    add x16, x25, #bed_x
    ldr q14, [x16]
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
    mov w8, #48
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
    mov w14, #LAYER_size
    mul w0, w0, w14
    add x0, x0, #64
    mov x22, x0
    ldr w0, [x25, #nlayers]
    lsl x8, x0, #3
    add x8, x8, #128
    mov x20, x8
    ldr w0, [x25, #ntri]
    mov w1, #(SPAN_SHARED & 65535)
    movk w1, #(SPAN_SHARED >> 16), lsl #16
    cmp w0, w1
    b.ls Lplan_layers_private
    lsl x4, x0, #3
    invoke map_pages
    str x0, [x25, #spans]
Lplan_layers_private:
    add x4, x21, x22
    address x4, x4, 12288
    add x4, x4, x20, lsl #2
    add x4, x4, x20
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
    add x0, x0, x20
    str x0, [x25, #layer_shift]
    add x0, x0, x20
    str x0, [x25, #span_at]
    add x0, x0, #3712
    str x0, [x25, #slots]
    invoke plan_bias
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

plan_bias:
    ldr x8, [x25, #layer_shift]
    ldr w2, [x25, #nlayers]
    ldr d5, [x24, #tolerance]
    ldr d8, [x24, #tiny]
    fneg d8, d8
    subs w2, w2, #1
    b.eq Lplan_bias_select
    ldr w1, [x25, #ntri]
    ldr x4, [x25, #tris]
    ldr d6, [x25, #levels_per]
    ldr d7, [x25, #level_shift]
    ldr d9, [x25, #first_plane]
    mov x10, x4
    mov w11, w1
Lplan_bias_flat:
    ldr s0, [x10, #8]
    ldr s1, [x10, #20]
    ldr s2, [x10, #32]
    fcmp s0, s1
    fccmp s0, s2, #0, eq
    b.ne Lplan_bias_skip
    fcvt d3, s0
    fmadd d3, d3, d6, d7
    fcvtns w0, d3
    cmp w0, w2
    b.hs Lplan_bias_skip
    scvtf d4, w0
    cmp w0, #0
    fcsel d4, d9, d4, eq
    fsub d3, d3, d4
    fabs d3, d3
    fcmp d3, d5
    b.le Lplan_bias_next
Lplan_bias_skip:
    add x10, x10, #50
    subs w11, w11, #1
    b.ne Lplan_bias_flat
    b Lplan_bias_select
Lplan_bias_next:
    ldr s0, [x4, #8]
    ldr s1, [x4, #20]
    ldr s2, [x4, #32]
    fmin s3, s0, s1
    fmax s4, s0, s1
    fmin s3, s3, s2
    fmax s4, s4, s2
    fcmp s3, s4
    cset w11, ne
    fcvt d3, s3
    fmadd d3, d3, d6, d7
    fcvtns w0, d3
    cmp w0, w2
    b.hs Lplan_bias_advance
    scvtf d4, w0
    cmp w0, #0
    fcsel d4, d9, d4, eq
    fsub d3, d3, d4
    fabs d3, d3
    fcmp d3, d5
    b.gt Lplan_bias_advance
    cbnz w11, Lplan_bias_mark
    ldr d0, [x4]
    ldr d1, [x4, #12]
    ldr d2, [x4, #24]
    fcvtl v0.2d, v0.2s
    fcvtl v1.2d, v1.2s
    fcvtl v2.2d, v2.2s
    fsub v1.2d, v1.2d, v0.2d
    fsub v2.2d, v2.2d, v0.2d
    ext v2.16b, v2.16b, v2.16b, #8
    fmul v1.2d, v1.2d, v2.2d
    dup d2, v1.d[1]
    fcmp d1, d2
    b.eq Lplan_bias_advance
    cset w12, lt
    ldr w13, [x25, #flip]
    eor w12, w12, w13
    mov w11, #2
    lsl w11, w11, w12
Lplan_bias_mark:
    ldr x12, [x8, x0, lsl #3]
    orr w12, w12, w11
    str x12, [x8, x0, lsl #3]
Lplan_bias_advance:
    add x4, x4, #50
    subs w1, w1, #1
    b.ne Lplan_bias_next
Lplan_bias_select:
    mov w11, #0
    ldr w1, [x25, #nlayers]
Lplan_bias_fill:
    ldr x12, [x8, x1, lsl #3]
    cmp w12, #3
    fcsel d0, d8, d5, eq
    cinc w11, w11, eq
    str d0, [x8, x1, lsl #3]
    subs w1, w1, #1
    b.ge Lplan_bias_fill
    str w11, [x25, #shifted_plane]
    ret

phase_count:
    mov w15, #0
    add x16, x25, #levels_per
    ld1r {v30.2d}, [x16]
    add x16, x25, #level_shift
    ld1r {v28.2d}, [x16]
    add x16, x25, #first_plane
    ld1r {v26.2d}, [x16]
    add x16, x24, #one
    ld1r {v24.2d}, [x16]
    ldr x19, [x25, #layer_shift]
    ldr w12, [x25, #shifted_plane]
    add x16, x24, #tolerance
    ld1r {v22.2d}, [x16]
    cmp w12, #0
    csel x19, x19, xzr, ne
Lphase_count_claim:
    mov w0, #1
    add x16, x25, #count_chunk
    ldaddal w0, w0, [x16]
    ldr w13, [x25, #nchunks]
    cmp w0, w13
    b.hs Lphase_count_done
    add w15, w15, #1
    mov w11, w0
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
    ldr x6, [x25, #spans]
    cbz x6, Lphase_count_private
    add x6, x6, x1, lsl #3
    b Lphase_count_spans
Lphase_count_private:
    ldr x6, [x28, #TC.spare]
    add x12, x6, x2, lsl #3
    str x12, [x28, #TC.spare]
Lphase_count_spans:
    ldr x12, [x25, #span_at]
    str x6, [x12, x11, lsl #3]
    cmp w2, #2
    b.lo Lphase_count_tri1
Lphase_count_tri2:
    ldr s0, [x4, #8]
    ldr s1, [x4, #20]
    ldr s2, [x4, #32]
    ldr s3, [x4, #58]
    ldr s4, [x4, #70]
    ldr s5, [x4, #82]
    zip1 v0.2s, v0.2s, v1.2s
    zip1 v2.2s, v2.2s, v3.2s
    zip1 v4.2s, v4.2s, v5.2s
    fcvtl v0.2d, v0.2s
    fcvtl v2.2d, v2.2s
    fcvtl v4.2d, v4.2s
    mov v16.16b, v28.16b
    mov v17.16b, v28.16b
    mov v18.16b, v28.16b
    fmla v16.2d, v0.2d, v30.2d
    fmla v17.2d, v2.2d, v30.2d
    fmla v18.2d, v4.2d, v30.2d
    cbnz x19, Lphase_count_shifted
    fadd v16.2d, v16.2d, v22.2d
    fadd v17.2d, v17.2d, v22.2d
    fadd v18.2d, v18.2d, v22.2d
    frintm v0.2d, v16.2d
    frintm v2.2d, v17.2d
    frintm v4.2d, v18.2d
    fadd v0.2d, v0.2d, v24.2d
    fadd v2.2d, v2.2d, v24.2d
    fadd v4.2d, v4.2d, v24.2d
    b Lphase_count_classify
Lphase_count_shifted:
    fcvtnu v20.2d, v16.2d
    fmov x12, d20
    umov x13, v20.d[1]
    ldr d20, [x19, x12, lsl #3]
    ldr d21, [x19, x13, lsl #3]
    ins v20.d[1], v21.d[0]
    fadd v16.2d, v16.2d, v20.2d
    frintm v0.2d, v16.2d
    fadd v0.2d, v0.2d, v24.2d
    fcvtnu v20.2d, v17.2d
    fmov x12, d20
    umov x13, v20.d[1]
    ldr d20, [x19, x12, lsl #3]
    ldr d21, [x19, x13, lsl #3]
    ins v20.d[1], v21.d[0]
    fadd v17.2d, v17.2d, v20.2d
    frintm v2.2d, v17.2d
    fadd v2.2d, v2.2d, v24.2d
    fcvtnu v20.2d, v18.2d
    fmov x12, d20
    umov x13, v20.d[1]
    ldr d20, [x19, x12, lsl #3]
    ldr d21, [x19, x13, lsl #3]
    ins v20.d[1], v21.d[0]
    fadd v18.2d, v18.2d, v20.2d
    frintm v4.2d, v18.2d
    fadd v4.2d, v4.2d, v24.2d
Lphase_count_classify:
    fcmge v6.2d, v16.2d, v26.2d
    fcmge v7.2d, v17.2d, v26.2d
    fcmge v8.2d, v18.2d, v26.2d
    fmaxnm v0.2d, v0.2d, v24.2d
    fmaxnm v2.2d, v2.2d, v24.2d
    fmaxnm v4.2d, v4.2d, v24.2d
    and v0.16b, v0.16b, v6.16b
    and v2.16b, v2.16b, v7.16b
    and v4.16b, v4.16b, v8.16b
    fcvtzs v0.2d, v0.2d
    fcvtzs v2.2d, v2.2d
    fcvtzs v4.2d, v4.2d
    xtn v0.2s, v0.2d
    xtn2 v0.4s, v2.2d
    xtn v4.2s, v4.2d
    fmov x12, d0
    lsr x13, x12, #32
    umov x16, v0.d[1]
    lsr x7, x16, #32
    fmov x8, d4
    lsr x9, x8, #32
    cmp w12, w13
    cset w17, gt
    csel w0, w12, w13, lt
    csel w1, w12, w13, gt
    cmp w13, w16
    cset w3, gt
    add w17, w17, w3, lsl #1
    cmp w12, w16
    cset w3, gt
    add w17, w17, w3, lsl #2
    cmp w16, w0
    csel w0, w16, w0, lt
    cmp w16, w1
    csel w1, w16, w1, gt
    add w12, w12, w13
    add w12, w12, w16
    sub w12, w12, w0
    sub w12, w12, w1
    orr w14, w0, w1, lsl #16
    orr w12, w12, w17, lsl #16
    orr x14, x14, x12, lsl #32
    str x14, [x6], #8
    cmp w0, w1
    b.eq Lphase_count_tri2_b
    ldr w12, [x5, x0, lsl #2]
    add w12, w12, #1
    str w12, [x5, x0, lsl #2]
    ldr w12, [x5, x1, lsl #2]
    sub w12, w12, #1
    str w12, [x5, x1, lsl #2]
Lphase_count_tri2_b:
    cmp w7, w8
    cset w17, gt
    csel w0, w7, w8, lt
    csel w1, w7, w8, gt
    cmp w8, w9
    cset w3, gt
    add w17, w17, w3, lsl #1
    cmp w7, w9
    cset w3, gt
    add w17, w17, w3, lsl #2
    cmp w9, w0
    csel w0, w9, w0, lt
    cmp w9, w1
    csel w1, w9, w1, gt
    add w7, w7, w8
    add w7, w7, w9
    sub w7, w7, w0
    sub w7, w7, w1
    orr w14, w0, w1, lsl #16
    orr w7, w7, w17, lsl #16
    orr x14, x14, x7, lsl #32
    str x14, [x6], #8
    cmp w0, w1
    b.eq Lphase_count_tri2_next
    ldr w12, [x5, x0, lsl #2]
    add w12, w12, #1
    str w12, [x5, x0, lsl #2]
    ldr w12, [x5, x1, lsl #2]
    sub w12, w12, #1
    str w12, [x5, x1, lsl #2]
Lphase_count_tri2_next:
    add x4, x4, #100
    sub w2, w2, #2
    cmp w2, #2
    b.hs Lphase_count_tri2
    cbz w2, Lphase_count_pref_init
Lphase_count_tri1:
    ldr x14, [x25, #layer_shift]
    ldr s0, [x4, #8]
    ldr s1, [x4, #20]
    ldr s2, [x4, #32]
    zip1 v0.2s, v0.2s, v1.2s
    fcvtl v0.2d, v0.2s
    fcvtl v2.2d, v2.2s
    mov v16.16b, v28.16b
    mov v17.16b, v28.16b
    fmla v16.2d, v0.2d, v30.2d
    fmla v17.2d, v2.2d, v30.2d
    fcvtnu v20.2d, v16.2d
    fmov x12, d20
    umov x13, v20.d[1]
    ldr d20, [x14, x12, lsl #3]
    ldr d21, [x14, x13, lsl #3]
    ins v20.d[1], v21.d[0]
    fadd v16.2d, v16.2d, v20.2d
    frintm v0.2d, v16.2d
    fadd v0.2d, v0.2d, v24.2d
    fcvtnu v20.2d, v17.2d
    fmov x12, d20
    umov x13, v20.d[1]
    ldr d20, [x14, x12, lsl #3]
    ldr d21, [x14, x13, lsl #3]
    ins v20.d[1], v21.d[0]
    fadd v17.2d, v17.2d, v20.2d
    frintm v2.2d, v17.2d
    fadd v2.2d, v2.2d, v24.2d
    fcmge v6.2d, v16.2d, v26.2d
    fcmge v7.2d, v17.2d, v26.2d
    fmaxnm v0.2d, v0.2d, v24.2d
    fmaxnm v2.2d, v2.2d, v24.2d
    and v0.16b, v0.16b, v6.16b
    and v2.16b, v2.16b, v7.16b
    fcvtzs v0.2d, v0.2d
    fcvtzs v2.2d, v2.2d
    xtn v0.2s, v0.2d
    xtn2 v0.4s, v2.2d
    fmov x12, d0
    lsr x13, x12, #32
    umov w16, v0.s[2]
    cmp w12, w13
    cset w17, gt
    csel w0, w12, w13, lt
    csel w1, w12, w13, gt
    cmp w13, w16
    cset w3, gt
    add w17, w17, w3, lsl #1
    cmp w12, w16
    cset w3, gt
    add w17, w17, w3, lsl #2
    cmp w16, w0
    csel w0, w16, w0, lt
    cmp w16, w1
    csel w1, w16, w1, gt
    add w12, w12, w13
    add w12, w12, w16
    sub w12, w12, w0
    sub w12, w12, w1
    orr w14, w0, w1, lsl #16
    orr w12, w12, w17, lsl #16
    orr x14, x14, x12, lsl #32
    str x14, [x6], #8
    cmp w0, w1
    b.eq Lphase_count_pref_init
    ldr w12, [x5, x0, lsl #2]
    add w12, w12, #1
    str w12, [x5, x0, lsl #2]
    ldr w12, [x5, x1, lsl #2]
    sub w12, w12, #1
    str w12, [x5, x1, lsl #2]
Lphase_count_pref_init:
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
    mov w1, w15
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
    address x16, x16, SCRATCH
    ldr w4, [x16]
    add x16, x28, x2, lsl #2
    address x16, x16, SCRATCH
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
    ldr w1, [x25, #ntri]
    lsr w1, w1, #28
    cbnz w1, Lplan_segments_large
    ldr w1, [x25, #pipelined]
    cbz w1, Lplan_segments_list
    ldr w2, [x25, #nthreads]
    ldr w1, [x25, #small_mesh]
    cbz w1, Lplan_segments_team
    mov w2, #6
Lplan_segments_team:
    ldr w1, [x25, #opt_threads]
    cbnz w1, Lplan_segments_slots
    lsl x1, x0, #2
    ldr w3, [x25, #ntri]
    mov w4, #58
    umaddl x1, w3, w4, x1
    mov x3, #(138 << 20)
    sub x3, x3, x1
    asr x3, x3, #23
    mov w4, #6
    cmp x3, x4
    csel x3, x3, x4, gt
    cmp w2, w3
    csel w2, w2, w3, lo
Lplan_segments_slots:
    str w2, [x25, #pipe_workers]
    mov x1, #-1
    add w3, w2, #4
    lsl x4, x1, x3
    mvn x4, x4
    str x4, [x25, #free_buffers]
    ldr w4, [x25, #reach_up]
    ldr w5, [x25, #reach_down]
    add w3, w3, #4
    add w3, w3, w4
    add w3, w3, w5
    lsl x1, x1, x3
    mvn x1, x1
    str x1, [x25, #free_slabs]
Lplan_segments_list:
    lsr x1, x0, #4
    mov x2, #131072
    cmp x1, x2
    csel x1, x1, x2, hi
    add x1, x1, #1
    udiv x7, x0, x1
    add x7, x7, #1
    lsl x4, x0, #2
    mov x2, #LIST_STRIDE
    add x4, x4, x2
    sub x3, x2, #1
    bic x4, x4, x3
    ldr x5, [x25, #layer_shift]
    mov x6, #0
Lplan_segments_shift:
    ldr x2, [x8, x6, lsl #3]
    udiv x2, x2, x1
    mul x2, x2, x4
    str x2, [x5, x6, lsl #3]
    add x6, x6, #1
    cmp w6, w10
    b.lo Lplan_segments_shift
    mul x4, x4, x7
    str x4, [x25, #crossed_bytes]
    invoke map_pages
    str x0, [x25, #crossed]
    ldr x5, [x25, #layer_shift]
    ldr w10, [x25, #nlayers]
    mov w6, #0
Lplan_segments_base:
    ldr x2, [x5, x6, lsl #3]
    add x2, x2, x0
    str x2, [x5, x6, lsl #3]
    add w6, w6, #1
    cmp w6, w10
    b.lo Lplan_segments_base
    ret
Lplan_segments_large:
    address x4, x25, loc194_message
    b die

phase_list:
    ldr x23, [x25, #layer_shift]
    mov w15, #0
    ldr w20, [x25, #count_stride]
    ldr w21, [x25, #chunk_size]
    ldr w22, [x25, #ntri]
Lphase_list_claim:
    mov w0, #1
    add x16, x25, #cut_chunk
    ldadd w0, w0, [x16]
    ldr w13, [x25, #nchunks]
    cmp w0, w13
    b.hs Lphase_list_done
    add w15, w15, #1
    ldr x5, [x25, #counts]
    umaddl x5, w20, w0, x5
    mul w1, w21, w0
    ldr x4, [x25, #span_at]
    ldr x4, [x4, x0, lsl #3]
    add w2, w1, w21
    cmp w2, w22
    csel w2, w2, w22, lo
Lphase_list_triangle:
    ldr x6, [x4], #8
    and w0, w6, #0xffff
    ubfx w7, w6, #16, #16
    subs w7, w7, w0
    b.eq Lphase_list_next
    ubfx x3, x6, #32, #16
    lsr x10, x6, #48
    sub w3, w3, w0
    add x14, x23, x0, lsl #3
    add x6, x5, x0, lsl #2
    orr w10, w10, w1, lsl #4
    add w11, w10, #8
    cmp w7, #1
    b.ne Lphase_list_multi
    ldr w8, [x6]
    cmp w3, #0
    csel w12, w10, w11, ne
    add w9, w8, #1
    ldr x13, [x14]
    str w12, [x13, x8, lsl #2]
    str w9, [x6]
    b Lphase_list_next
Lphase_list_multi:
    sub w3, w7, w3
Lphase_list_layer:
    ldr w8, [x6]
    cmp w7, w3
    csel w12, w10, w11, hi
    add w9, w8, #1
    ldr x13, [x14], #8
    str w12, [x13, x8, lsl #2]
    str w9, [x6], #4
    subs w7, w7, #1
    b.ne Lphase_list_layer
Lphase_list_next:
    add w1, w1, #1
    cmp w1, w2
    b.lo Lphase_list_triangle
    b Lphase_list_claim
Lphase_list_done:
    mov w1, w15
    ret

.macro cut_edges turned
1:
    ldr w8, [x4], #4
    and w9, w8, #15
    lsr w8, w8, #4
    ldr w9, [x19, x9, lsl #2]
    umaddl x8, w8, w20, x6
    ubfx w10, w9, #0, #8
    ubfx w11, w9, #8, #8
    ubfx w12, w9, #16, #8
    lsr w9, w9, #24
    add x13, x8, #8
    ldr d0, [x8, x10]
    ldr d1, [x8, x11]
    ldr d2, [x8, x12]
    ldr d3, [x8, x9]
    ldr s4, [x13, x10]
    ldr s5, [x13, x11]
    ldr s6, [x13, x12]
    ldr s7, [x13, x9]
.if \turned
    cut_turn v0
    cut_turn v1
    cut_turn v2
    cut_turn v3
.endif
    zip1 v4.2s, v4.2s, v6.2s
    zip1 v5.2s, v5.2s, v7.2s
    fcvtl v0.2d, v0.2s
    fcvtl v1.2d, v1.2s
    fcvtl v2.2d, v2.2s
    fcvtl v3.2d, v3.2s
    fcvtl v4.2d, v4.2s
    fcvtl v5.2d, v5.2s
    mov v16.16b, v24.16b
    mov v17.16b, v24.16b
    mov v18.16b, v24.16b
    mov v19.16b, v24.16b
    mov v6.16b, v28.16b
    mov v7.16b, v28.16b
    fmla v16.2d, v0.2d, v26.2d
    fmla v17.2d, v1.2d, v26.2d
    fmla v18.2d, v2.2d, v26.2d
    fmla v19.2d, v3.2d, v26.2d
    fmla v6.2d, v4.2d, v30.2d
    fmla v7.2d, v5.2d, v30.2d
    fsub v17.2d, v17.2d, v16.2d
    fsub v19.2d, v19.2d, v18.2d
    fsub v7.2d, v7.2d, v6.2d
    dup v0.2d, v7.d[0]
    dup v1.2d, v7.d[1]
    fdiv v17.2d, v17.2d, v0.2d
    fdiv v19.2d, v19.2d, v1.2d
    fsub v6.2d, v25.2d, v6.2d
    fmla v16.2d, v17.2d, v6.d[0]
    fmla v18.2d, v19.2d, v6.d[1]
    fcvtns v16.2d, v16.2d
    fcvtns v18.2d, v18.2d
    uzp1 v16.4s, v16.4s, v18.4s
    str q16, [x5], #16
    subs w1, w1, #1
    b.ne 1b
    ret
.endm

.macro cut_turn from
    rev64 v17.2s, \from\().2s
    eor v17.8b, v17.8b, v21.8b
    fmul v17.2s, v17.2s, v22.2s
    fmla v17.2s, \from\().2s, v23.2s
    mov \from\().8b, v17.8b
.endm

cut_layer:
    add x16, x25, #level_shift
    ld1r {v28.2d}, [x16]
    add x16, x25, #levels_per
    ld1r {v30.2d}, [x16]
    add x16, x25, #shift_xy
    ldr q24, [x16]
    add x16, x25, #units_per
    ld1r {v26.2d}, [x16]
    ldr d29, [x25, #first_plane]
    add x16, x24, #rotate_flip
    ldr q21, [x16]
    add x16, x25, #rot_s
    ld1r {v22.4s}, [x16]
    add x16, x25, #rot_c
    ld1r {v23.4s}, [x16]
    scvtf d25, w0
    cmp w0, #0
    fcsel d25, d29, d25, eq
    dup v25.2d, v25.d[0]
    ldr x6, [x25, #tris]
    ldr w7, [x25, #flip]
    add x19, x24, #cut_table
    add x19, x19, x7, lsl #6
    mov w20, #50
    ldr w12, [x25, #rot_s]
    cbnz w12, Lcut_layer_turned
    cut_edges 0
Lcut_layer_turned:
    cut_edges 1
.p2align 6
