plan_raster:
    add x16, x25, #model_size
    ldr q0, [x16]
    add x16, x25, #bed_x
    ldr q2, [x16]
    fsub v2.2d, v2.2d, v0.2d
    ldr q29, [x24, #half]
    fmul v2.2d, v2.2d, v29.2d
    add x16, x24, #five
    ld1r {v4.2d}, [x16]
    fmul v2.2d, v2.2d, v4.2d
    fmul v0.2d, v0.2d, v4.2d
    fcvtns v2.2d, v2.2d
    xtn v2.2s, v2.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fmov w0, s2
    sub w0, w0, #16
    str w0, [x25, #raster_x]
    umov w0, v2.s[1]
    sub w0, w0, #16
    str w0, [x25, #raster_y]
    fmov w0, s0
    add w0, w0, #95
    lsr w0, w0, #6
    lsl w0, w0, #3
    str w0, [x25, #raster_stride]
    umov w2, v0.s[1]
    add w2, w2, #32
    str w2, [x25, #raster_rows]
    mul w0, w0, w2
    add w0, w0, #63
    mov w13, #-64
    and w0, w0, w13
    add x16, x25, #raster_size
    str x0, [x16]
    ldr w1, [x25, #nlayers]
    add w1, w1, #16
    mul x1, x1, x0
    lsl x4, x1, #1
    ldr w12, [x25, #supports]
    cmp w12, #0
    b.eq Lplan_raster_alloc
    add x4, x4, x1
    add x4, x4, x0
    mov x13, #8192
    add x4, x4, x13
Lplan_raster_alloc:
    mov x19, x1
    invoke map_pages
    add x16, x25, #raster_size
    ldr x2, [x16]
    add x0, x0, x2, lsl #3
    add x16, x25, #model_grid
    str x0, [x16]
    add x0, x0, x19
    add x16, x25, #need_grid
    str x0, [x16]
    add x0, x0, x19
    add x16, x25, #support_grid
    str x0, [x16]
    add x0, x0, x19
    address x0, x0, 4096
    add x16, x25, #raster_size
    ldr x1, [x16]
    lsl x1, x1, #3
    sub x0, x0, x1
    add x16, x25, #low_grid
    str x0, [x16]
    ldr w0, [x25, #height_um]
    lsr w0, w0, #1
    add w0, w0, #200
    mov w2, #0
    ldr w13, [x25, #height_um]
    udiv w12, w0, w13
    msub w2, w12, w13, w0
    mov w0, w12
    str w0, [x25, #gap_steps]
    ret

rasterize:
    ldr w12, [x25, #shell_only]
    cmp w12, #0
    b.eq Lrasterize_solid
    invoke inner_walls
    str wzr, [x28, #TC.nlines]
    b Lrasterize_grid
Lrasterize_solid:
    add x4, x28, #TC.setN0
    mov w0, #4
    invoke hatch
Lrasterize_grid:
    add x16, x25, #raster_size
    ldr x5, [x16]
    ldr w0, [x28, #TC.layer]
    mul x5, x5, x0
    add x16, x25, #model_grid
    ldr x13, [x16]
    add x5, x5, x13
    ldr w23, [x25, #raster_stride]
    area x21, CROSS_SORT
    address x22, x28, LINE_FIRST
    mov w19, #0
    add x16, x24, #cell_inv
    ld1r {v12.2d}, [x16]
    add x16, x25, #raster_x
    ldr d14, [x16]
Lrasterize_row:
    ldr w13, [x28, #TC.nlines]
    cmp w19, w13
    b.hs Lrasterize_edges
    ldr w20, [x28, #TC.jbase]
    add w20, w20, w19
    ldr w13, [x25, #raster_y]
    sub w20, w20, w13
    ldr w13, [x25, #raster_rows]
    cmp w20, w13
    b.hs Lrasterize_next
    mul w20, w20, w23
    add x20, x20, x5
    ldr w8, [x22, x19, lsl #2]
    add x16, x22, x19, lsl #2
    ldr w9, [x16, #4]
Lrasterize_pair:
    add w0, w8, #1
    cmp w0, w9
    b.hs Lrasterize_next
    add x16, x21, x8, lsl #3
    ldr s0, [x16, #4]
    add x16, x21, x8, lsl #3
    add x16, x16, #12
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    fmul v0.2d, v0.2d, v12.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fmov w0, s0
    umov w2, v0.s[1]
    ldr w13, [x25, #raster_x]
    sub w0, w0, w13
    ldr w13, [x25, #raster_x]
    sub w2, w2, w13
    add w8, w8, #2
    lsl w1, w23, #3
    cmp w2, w1
    b.hs Lrasterize_pair
    cmp w0, w2
    b.hi Lrasterize_pair
    mov w1, w0
    lsr w0, w0, #6
    mov x10, #-1
    lsl x10, x10, x1
    mov w1, w2
    lsr w2, w2, #6
    mvn w1, w1
    mov x11, #-1
    lsr x11, x11, x1
    cmp w0, w2
    b.eq Lrasterize_same
    ldr x12, [x20, x0, lsl #3]
    orr x12, x12, x10
    str x12, [x20, x0, lsl #3]
Lrasterize_more:
    add w0, w0, #1
    cmp w0, w2
    b.hs Lrasterize_end
    mov x13, #-1
    str x13, [x20, x0, lsl #3]
    b Lrasterize_more
Lrasterize_same:
    and x11, x11, x10
Lrasterize_end:
    ldr x12, [x20, x2, lsl #3]
    orr x12, x12, x11
    str x12, [x20, x2, lsl #3]
    b Lrasterize_pair
Lrasterize_next:
    add w19, w19, #1
    b Lrasterize_row
Lrasterize_edges:
    area x8, PV_X
    area x9, PV_Y
    mov w19, #0
    lsl w21, w23, #3
Lrasterize_path:
    ldr w13, [x28, #TC.npath]
    cmp w19, w13
    b.hs Lrasterize_done
    add x16, x28, x19, lsl #2
    movz x17, #0xbb80, lsl #0
    movk x17, #0x1e0e, lsl #16
    add x16, x16, x17
    ldr w4, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0xccc0, lsl #0
    movk x17, #0x1e1e, lsl #16
    add x16, x16, x17
    ldr w20, [x16]
    add w20, w20, w4
    add w19, w19, #1
    ldr s0, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    fmul v0.2d, v0.2d, v12.2d
Lrasterize_edge:
    add w4, w4, #1
    ldr s2, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fmul v2.2d, v2.2d, v12.2d
    fsub v4.2d, v2.2d, v0.2d
    ldr q29, [x24, #abs_mask]
    and v6.16b, v4.16b, v29.16b
    zip2 v8.2d, v6.2d, v6.2d
    fmaxnm d6, d6, d8
    fcvtzs w1, d6
    add w1, w1, #1
    scvtf d6, w1
    dup v6.2d, v6.d[0]
    fdiv v4.2d, v4.2d, v6.2d
    add w1, w1, #1
Lrasterize_point:
    fcvtns v29.2d, v0.2d
    xtn v6.2s, v29.2d
    sub v6.4s, v6.4s, v14.4s
    fmov w0, s6
    umov w2, v6.s[1]
    cmp w0, w21
    b.hs Lrasterize_skip
    ldr w13, [x25, #raster_rows]
    cmp w2, w13
    b.hs Lrasterize_skip
    mul w2, w2, w23
    add x16, x5, x2
    asr w13, w0, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    orr w12, w12, w14
    str w12, [x16]
Lrasterize_skip:
    fadd v0.2d, v0.2d, v4.2d
    subs w1, w1, #1
    b.ne Lrasterize_point
    mov v0.16b, v2.16b
    add w0, w4, #1
    cmp w0, w20
    b.lo Lrasterize_edge
    b Lrasterize_path
Lrasterize_done:
    ret

phase_need:
    ldr w23, [x25, #raster_stride]
    add x16, x25, #raster_size
    ldr x22, [x16]
Lphase_need_claim:
    mov w0, #1
    add x16, x25, #next_need
    ldaddal w0, w0, [x16]
    add w0, w0, #1
    ldr w13, [x25, #nlayers]
    cmp w0, w13
    b.hs Lphase_need_done
    mul x0, x0, x22
    add x16, x25, #model_grid
    ldr x4, [x16]
    add x16, x25, #need_grid
    ldr x5, [x16]
    add x4, x4, x0
    add x5, x5, x0
    sub x4, x4, x22
    mov w19, #0
    ldr w21, [x25, #gap_steps]
    subs w21, w21, #1
    b.eq Lphase_need_pitch
    mul x21, x21, x22
    mov x2, x4
    sub x2, x2, x21
Lphase_need_fine:
    ldp q0, q1, [x2]
    sub x16, x2, #8
    ldp q2, q3, [x16]
    add x16, x2, #8
    ldp q4, q5, [x16]
    mov x0, x2
    mov x1, x2
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ldp q28, q29, [x4]
    orr v20.16b, v20.16b, v28.16b
    orr v21.16b, v21.16b, v29.16b
    add x2, x2, #32
    b Lphase_need_write
Lphase_need_pitch:
    ldr w12, [x25, #height_um]
    cmp w12, #300
    b.lo Lphase_need_standard
    ldp q0, q1, [x4]
    sub x16, x4, #8
    ldp q2, q3, [x16]
    add x16, x4, #8
    ldp q4, q5, [x16]
    mov x0, x4
    mov x1, x4
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    b Lphase_need_write
Lphase_need_standard:
    ldp q0, q1, [x4]
    sub x16, x4, #8
    ldp q2, q3, [x16]
    add x16, x4, #8
    ldp q4, q5, [x16]
    mov x0, x4
    mov x1, x4
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
Lphase_need_write:
    add x16, x4, x22
    ldp q28, q29, [x16]
    bic v6.16b, v28.16b, v20.16b
    bic v7.16b, v29.16b, v21.16b
    add x16, x5, x19
    stp q6, q7, [x16]
    add x4, x4, #32
    add x19, x19, #32
    cmp x19, x22
    b.hs Lphase_need_claim
    cmp x21, #0
    b.ne Lphase_need_fine
    b Lphase_need_pitch
Lphase_need_done:
    ret

phase_columns:
    ldr w23, [x25, #raster_stride]
    add x16, x25, #raster_size
    ldr x22, [x16]
    ldr w21, [x25, #gap_steps]
    mul x21, x21, x22
Lphase_columns_claim:
    mov w0, #32
    add x16, x25, #next_column
    ldaddal w0, w0, [x16]
    cmp x0, x22
    b.hs Lphase_columns_done
    mov x19, x0
    ldr w20, [x25, #nlayers]
    mov x0, x20
    mul x0, x0, x22
    add x0, x0, x19
    add x16, x25, #model_grid
    ldr x4, [x16]
    add x4, x4, x0
    add x16, x25, #need_grid
    ldr x5, [x16]
    add x5, x5, x0
    add x5, x5, x21
    add x16, x25, #support_grid
    ldr x2, [x16]
    add x2, x2, x0
    movi v10.2d, #0
    movi v11.2d, #0
Lphase_columns_down:
    sub x4, x4, x22
    sub x2, x2, x22
    ldp q0, q1, [x5]
    sub x16, x5, #8
    ldp q2, q3, [x16]
    add x16, x5, #8
    ldp q4, q5, [x16]
    mov x0, x5
    mov x1, x5
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #3
    shl v23.2d, v1.2d, #3
    ushr v24.2d, v2.2d, #61
    ushr v25.2d, v3.2d, #61
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #3
    ushr v23.2d, v1.2d, #3
    shl v24.2d, v4.2d, #61
    shl v25.2d, v5.2d, #61
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    mov v12.16b, v20.16b
    mov v13.16b, v21.16b
    orr v10.16b, v10.16b, v20.16b
    orr v11.16b, v11.16b, v21.16b
    sub x5, x5, x22
    orr v28.16b, v10.16b, v11.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cmp w12, #0
    b.eq Lphase_columns_next
    ldp q0, q1, [x4]
    sub x16, x4, #8
    ldp q2, q3, [x16]
    add x16, x4, #8
    ldp q4, q5, [x16]
    mov x0, x4
    mov x1, x4
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #3
    shl v23.2d, v1.2d, #3
    ushr v24.2d, v2.2d, #61
    ushr v25.2d, v3.2d, #61
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #3
    ushr v23.2d, v1.2d, #3
    shl v24.2d, v4.2d, #61
    shl v25.2d, v5.2d, #61
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
    mov x8, x4
    mov x9, x4
    ldr w10, [x25, #gap_steps]
Lphase_columns_gap:
    add x8, x8, x22
    sub x9, x9, x22
    ldp q0, q1, [x8]
    sub x16, x8, #8
    ldp q2, q3, [x16]
    add x16, x8, #8
    ldp q4, q5, [x16]
    mov x0, x8
    mov x1, x8
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
    ldr w12, [x25, #gap_steps]
    cmp w12, #1
    b.ne Lphase_columns_fullgap
    ldp q0, q1, [x9]
    sub x16, x9, #8
    ldp q2, q3, [x16]
    add x16, x9, #8
    ldp q4, q5, [x16]
    mov x0, x9
    mov x1, x9
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    bic v20.16b, v20.16b, v12.16b
    bic v21.16b, v21.16b, v13.16b
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
    b Lphase_columns_tight
Lphase_columns_fullgap:
    ldp q0, q1, [x9]
    sub x16, x9, #8
    ldp q2, q3, [x16]
    add x16, x9, #8
    ldp q4, q5, [x16]
    mov x0, x9
    mov x1, x9
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
Lphase_columns_tight:
    subs w10, w10, #1
    b.ne Lphase_columns_gap
    stp q10, q11, [x2]
Lphase_columns_next:
    subs w20, w20, #1
    b.ne Lphase_columns_down
    add x16, x25, #need_grid
    ldr x5, [x16]
    add x5, x5, x19
    add x5, x5, x22
    ldp q0, q1, [x5]
    sub x16, x5, #8
    ldp q2, q3, [x16]
    add x16, x5, #8
    ldp q4, q5, [x16]
    mov x0, x5
    mov x1, x5
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    mov v8.16b, v20.16b
    mov v9.16b, v21.16b
    ldp q0, q1, [x4]
    sub x16, x4, #8
    ldp q2, q3, [x16]
    add x16, x4, #8
    ldp q4, q5, [x16]
    mov x0, x4
    mov x1, x4
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #2
    shl v23.2d, v1.2d, #2
    ushr v24.2d, v2.2d, #62
    ushr v25.2d, v3.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #2
    ushr v23.2d, v1.2d, #2
    shl v24.2d, v4.2d, #62
    shl v25.2d, v5.2d, #62
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    shl v22.2d, v0.2d, #3
    shl v23.2d, v1.2d, #3
    ushr v24.2d, v2.2d, #61
    ushr v25.2d, v3.2d, #61
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #3
    ushr v23.2d, v1.2d, #3
    shl v24.2d, v4.2d, #61
    shl v25.2d, v5.2d, #61
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    bic v8.16b, v8.16b, v20.16b
    bic v9.16b, v9.16b, v21.16b
    bic v10.16b, v10.16b, v8.16b
    bic v11.16b, v11.16b, v9.16b
    stp q10, q11, [x2]
    add x16, x25, #low_grid
    ldr x0, [x16]
    add x16, x0, x19
    stp q8, q9, [x16]
    b Lphase_columns_claim
Lphase_columns_done:
    ret

ground_columns:
    ldr w12, [x25, #supports]
    cmp w12, #0
    b.eq Lground_columns_done
    ldr w23, [x25, #raster_stride]
    add x16, x25, #raster_size
    ldr x22, [x16]
    add x16, x25, #support_grid
    ldr x4, [x16]
    add x16, x25, #model_grid
    ldr x5, [x16]
    ldr w0, [x25, #gap_steps]
    mul x0, x0, x22
    sub x5, x5, x0
    ldr w20, [x25, #nlayers]
    subs w20, w20, #1
    b.eq Lground_columns_done
Lground_columns_layer:
    mov x19, x22
Lground_columns_up:
    add x16, x4, x22
    ldp q10, q11, [x16]
    orr v28.16b, v10.16b, v11.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cmp w12, #0
    b.eq Lground_columns_next
    ldp q0, q1, [x4]
    sub x16, x4, #8
    ldp q2, q3, [x16]
    add x16, x4, #8
    ldp q4, q5, [x16]
    mov x0, x4
    mov x1, x4
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    mov v12.16b, v20.16b
    mov v13.16b, v21.16b
    ldp q0, q1, [x5]
    sub x16, x5, #8
    ldp q2, q3, [x16]
    add x16, x5, #8
    ldp q4, q5, [x16]
    mov x0, x5
    mov x1, x5
    add x0, x0, x23
    sub x1, x1, x23
    ldp q28, q29, [x0]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x0, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x0, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    ldp q28, q29, [x1]
    orr v0.16b, v0.16b, v28.16b
    orr v1.16b, v1.16b, v29.16b
    sub x16, x1, #8
    ldp q28, q29, [x16]
    orr v2.16b, v2.16b, v28.16b
    orr v3.16b, v3.16b, v29.16b
    add x16, x1, #8
    ldp q28, q29, [x16]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    shl v22.2d, v0.2d, #1
    shl v23.2d, v1.2d, #1
    ushr v24.2d, v2.2d, #63
    ushr v25.2d, v3.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    ushr v22.2d, v0.2d, #1
    ushr v23.2d, v1.2d, #1
    shl v24.2d, v4.2d, #63
    shl v25.2d, v5.2d, #63
    orr v20.16b, v20.16b, v22.16b
    orr v21.16b, v21.16b, v23.16b
    orr v20.16b, v20.16b, v24.16b
    orr v21.16b, v21.16b, v25.16b
    orr v20.16b, v20.16b, v12.16b
    orr v21.16b, v21.16b, v13.16b
    ldr w0, [x25, #gap_steps]
    mul x0, x0, x22
    add x16, x5, x0
    ldp q28, q29, [x16]
    orr v20.16b, v20.16b, v28.16b
    orr v21.16b, v21.16b, v29.16b
    and v10.16b, v10.16b, v20.16b
    and v11.16b, v11.16b, v21.16b
    add x16, x4, x22
    stp q10, q11, [x16]
Lground_columns_next:
    add x4, x4, #32
    add x5, x5, #32
    subs x19, x19, #32
    b.ne Lground_columns_up
    subs w20, w20, #1
    b.ne Lground_columns_layer
Lground_columns_done:
    ret

support_paths:
    ldr w12, [x25, #supports]
    cmp w12, #0
    b.eq Lsupport_paths_done
    ldr w0, [x28, #TC.layer]
    add x16, x25, #raster_size
    ldr x23, [x16]
    mul x0, x0, x23
    add x16, x25, #support_grid
    ldr x13, [x16]
    add x0, x0, x13
    mov x21, x0
    ldr w22, [x25, #raster_stride]
    str wzr, [x28, #TC.light]
    ldr w12, [x28, #TC.layer]
    cmp w12, #0
    b.ne Lsupport_paths_normal
    str x21, [sp, #-16]!
    add x16, x25, #low_grid
    ldr x21, [x16]
    mov w13, #1
    str w13, [x28, #TC.light]
    invoke Lsupport_paths_normal
    ldr x21, [sp], #16
    str wzr, [x28, #TC.light]
Lsupport_paths_normal:
    mov x0, x21
    add x16, x25, #support_grid
    ldr x13, [x16]
    sub x0, x0, x13
    sub x0, x0, x23
    add x16, x25, #model_grid
    ldr x13, [x16]
    add x0, x0, x13
    add x16, x28, #TC.map
    str x0, [x16]
    ldr w1, [x25, #raster_rows]
    str w1, [x28, #TC.rows]
    str wzr, [x28, #TC.turned]
    ldr w12, [x28, #TC.layer]
    mov w13, #1
    tst w12, w13
    b.eq Lsupport_paths_along
    invoke cross_support
Lsupport_paths_along:
    mov w20, #0
Lsupport_paths_row:
    add x8, x21, x22
    mov x9, x21
    mov w19, #0
    mov w10, #0
Lsupport_paths_word:
    ldr x0, [x9]
    mov w13, #1
    tst w20, w13
    b.eq Lsupport_paths_regular
    mov x2, x9
    sub x2, x2, x22
    ldr x1, [x2]
    ldr x13, [x9, x22]
    orr x1, x1, x13
    bic x0, x0, x1
Lsupport_paths_regular:
    mov w11, #14
    ldr w12, [x28, #TC.light]
    cmp w12, #0
    b.ne Lsupport_paths_scan
    ldr w12, [x28, #TC.turned]
    cmp w12, #0
    b.ne Lsupport_paths_body
    ldr x1, [x9, x23]
    add x16, x9, x23, lsl #1
    ldr x13, [x16]
    and x1, x1, x13
    mvn x1, x1
    and x1, x1, x0
    mov w11, #10
    cmp x1, #0
    b.ne Lsupport_paths_scan
Lsupport_paths_body:
    mov w11, #9
    ldr w12, [x28, #TC.layer]
    cmp w12, #0
    b.eq Lsupport_paths_scan
    mov w13, #3
    tst w20, w13
    b.eq Lsupport_paths_scan
    mov x1, x22
    lsl x1, x1, #1
    mov x4, x9
    sub x4, x4, x1
    ldr x2, [x4]
    ldr x13, [x9, x1]
    and x2, x2, x13
    bic x0, x0, x2
Lsupport_paths_scan:
    cmp w10, #0
    b.ne Lsupport_paths_continue
Lsupport_paths_find:
    cmp x0, #0
    b.eq Lsupport_paths_next
    rbit x1, x0
    clz x1, x1
    add w10, w19, w1
    str w11, [x28, #TC.save + 152]
    mov x2, #-1
    mov x12, #-1
    lsl x12, x12, x1
    cmp x1, #64
    csel x12, x12, xzr, lo
    bic x2, x2, x12
    orr x0, x0, x2
Lsupport_paths_continue:
    mvn x0, x0
    cmp x0, #0
    b.eq Lsupport_paths_next
    rbit x1, x0
    clz x1, x1
    add w2, w19, w1
    mvn x0, x0
    mov x4, #-1
    lsl x4, x4, x1
    and x0, x0, x4
    str x0, [sp, #-16]!
    str x8, [sp, #-16]!
    str x9, [sp, #-16]!
    str x11, [sp, #-16]!
    invoke Lsupport_paths_line
    ldr x11, [sp], #16
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    ldr x0, [sp], #16
    mov w10, #0
    b Lsupport_paths_find
Lsupport_paths_next:
    add w19, w19, #64
    add x9, x9, #8
    cmp x9, x8
    b.lo Lsupport_paths_word
    add x21, x21, x22
    add x16, x28, #TC.map
    ldr x0, [x16]
    add x0, x0, x22
    add x16, x28, #TC.map
    str x0, [x16]
    add w20, w20, #1
    ldr w13, [x28, #TC.rows]
    cmp w20, w13
    b.lo Lsupport_paths_row
Lsupport_paths_done:
    ret
Lsupport_paths_line:
    sub w2, w2, w10
    cmp w2, #2
    b.lo Lsupport_paths_done
    ldr w12, [x28, #TC.layer]
    cmp w12, #0
    b.eq Lsupport_paths_emit
    ldr w12, [x28, #TC.turned]
    cmp w12, #0
    b.ne Lsupport_paths_across
    add x16, x28, #TC.map
    ldr x5, [x16]
    str x2, [sp, #-16]!
    str x10, [sp, #-16]!
    invoke touches_model
    ldr x10, [sp], #16
    ldr x2, [sp], #16
    cmp w0, #0
    b.eq Lsupport_paths_emit
    mov w13, #13
    str w13, [x28, #TC.save + 152]
Lsupport_paths_emit:
    ldr w13, [x25, #raster_x]
    add w10, w10, w13
    add w2, w2, w10
    sub w2, w2, #1
    mov w14, #20000
    mul w10, w10, w14
    mov w14, #20000
    mul w2, w2, w14
    ldr w1, [x25, #raster_y]
    add w1, w1, w20
    mov w14, #20000
    mul w1, w1, w14
    ldr w0, [x25, #bed_limit]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w2, w0
    csel w2, w0, w2, gt
    ldr w0, [x25, #support_margin]
    cmp w10, w0
    csel w10, w0, w10, lt
    cmp w2, w10
    b.le Lsupport_paths_done
    cmp w1, w0
    b.lt Lsupport_paths_done
    ldr w0, [x25, #bed_limit + 4]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w1, w0
    b.gt Lsupport_paths_done
    ldr w4, [x28, #TC.npoint]
    add x16, x28, x4, lsl #2
    movz x17, #0x87c0, lsl #0
    movk x17, #0x1c8e, lsl #16
    add x16, x16, x17
    str w10, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x87c4, lsl #0
    movk x17, #0x1c8e, lsl #16
    add x16, x16, x17
    str w2, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x9900, lsl #0
    movk x17, #0x1d0e, lsl #16
    add x16, x16, x17
    str w1, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x9904, lsl #0
    movk x17, #0x1d0e, lsl #16
    add x16, x16, x17
    str w1, [x16]
    b Lsupport_paths_path
Lsupport_paths_across:
    ldr w13, [x25, #raster_y]
    add w10, w10, w13
    add w2, w2, w10
    sub w2, w2, #1
    mov w14, #20000
    mul w10, w10, w14
    mov w14, #20000
    mul w2, w2, w14
    ldr w1, [x25, #raster_x]
    add w1, w1, w20
    mov w14, #20000
    mul w1, w1, w14
    ldr w0, [x25, #bed_limit + 4]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w2, w0
    csel w2, w0, w2, gt
    ldr w0, [x25, #support_margin]
    cmp w10, w0
    csel w10, w0, w10, lt
    cmp w2, w10
    b.le Lsupport_paths_done
    cmp w1, w0
    b.lt Lsupport_paths_done
    ldr w0, [x25, #bed_limit]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w1, w0
    b.gt Lsupport_paths_done
    ldr w4, [x28, #TC.npoint]
    add x16, x28, x4, lsl #2
    movz x17, #0x9900, lsl #0
    movk x17, #0x1d0e, lsl #16
    add x16, x16, x17
    str w10, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x9904, lsl #0
    movk x17, #0x1d0e, lsl #16
    add x16, x16, x17
    str w2, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x87c0, lsl #0
    movk x17, #0x1c8e, lsl #16
    add x16, x16, x17
    str w1, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x87c4, lsl #0
    movk x17, #0x1c8e, lsl #16
    add x16, x16, x17
    str w1, [x16]
Lsupport_paths_path:
    mov w2, #2
    ldr w1, [x28, #TC.save + 152]
    ldr d29, [x25, #width_inner]
    fcvt s0, d29
    b add_path

touches_model:
    sub w4, w10, #2
    add w2, w2, w10
    add w2, w2, #1
    mov w1, w4
    lsr w4, w4, #6
    add x5, x5, x4, lsl #3
    mov x0, #-1
    lsl x0, x0, x1
    mov w1, w2
    lsr w2, w2, #6
    sub w2, w2, w4
    mvn w1, w1
    mov x4, #-1
    lsr x4, x4, x1
Ltouches_model_check:
    cmp w2, #0
    b.ne Ltouches_model_word
    and x0, x0, x4
Ltouches_model_word:
    mov x1, x5
    sub x1, x1, x22
    ldr x8, [x5]
    ldr x13, [x1]
    orr x8, x8, x13
    ldr x13, [x5, x22]
    orr x8, x8, x13
    sub x1, x1, x22
    ldr x13, [x1]
    orr x8, x8, x13
    add x16, x5, x22, lsl #1
    ldr x13, [x16]
    orr x8, x8, x13
    tst x8, x0
    b.ne Ltouches_model_yes
    add x5, x5, #8
    mov x0, #-1
    subs w2, w2, #1
    b.pl Ltouches_model_check
    mov w0, #0
    ret
Ltouches_model_yes:
    mov w0, #1
    ret

cross_support:
    mov x4, x21
    sub x4, x4, x23
    mov w1, #0
    movi v6.2d, #0
    movi v7.2d, #0
Lcross_support_check:
    add x16, x21, x1
    ldp q0, q1, [x16]
    add x16, x4, x1
    ldp q2, q3, [x16]
    add x0, x21, x1
    add x16, x0, x23
    ldp q28, q29, [x16]
    and v2.16b, v2.16b, v28.16b
    and v3.16b, v3.16b, v29.16b
    add x16, x0, x23, lsl #1
    ldp q28, q29, [x16]
    and v2.16b, v2.16b, v28.16b
    and v3.16b, v3.16b, v29.16b
    bic v2.16b, v0.16b, v2.16b
    bic v3.16b, v1.16b, v3.16b
    orr v28.16b, v2.16b, v3.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cmp w12, #0
    b.ne Lcross_support_done
    shl v10.2d, v0.2d, #1
    shl v11.2d, v1.2d, #1
    sub x16, x0, #8
    ldp q14, q15, [x16]
    ushr v14.2d, v14.2d, #63
    ushr v15.2d, v15.2d, #63
    orr v10.16b, v10.16b, v14.16b
    orr v11.16b, v11.16b, v15.16b
    ushr v12.2d, v0.2d, #1
    ushr v13.2d, v1.2d, #1
    add x16, x0, #8
    ldp q14, q15, [x16]
    shl v14.2d, v14.2d, #63
    shl v15.2d, v15.2d, #63
    orr v12.16b, v12.16b, v14.16b
    orr v13.16b, v13.16b, v15.16b
    orr v10.16b, v10.16b, v12.16b
    orr v11.16b, v11.16b, v13.16b
    bic v10.16b, v0.16b, v10.16b
    bic v11.16b, v1.16b, v11.16b
    orr v28.16b, v10.16b, v11.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cmp w12, #0
    b.ne Lcross_support_done
    add x16, x0, x22
    ldp q4, q5, [x16]
    sub x0, x0, x22
    ldp q28, q29, [x0]
    orr v4.16b, v4.16b, v28.16b
    orr v5.16b, v5.16b, v29.16b
    bic v4.16b, v0.16b, v4.16b
    bic v5.16b, v1.16b, v5.16b
    orr v28.16b, v4.16b, v5.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cmp w12, #0
    b.ne Lcross_support_done
    orr v6.16b, v6.16b, v0.16b
    orr v7.16b, v7.16b, v1.16b
    add x1, x1, #32
    cmp x1, x23
    b.lo Lcross_support_check
    orr v28.16b, v6.16b, v7.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cmp w12, #0
    b.eq Lcross_support_done
    mov w13, #1
    str w13, [x28, #TC.turned]
    lsl w0, w22, #3
    str w0, [x28, #TC.rows]
    ldr w11, [x25, #raster_rows]
    add w11, w11, #63
    lsr w11, w11, #6
    lsl w11, w11, #3
    mul w0, w0, w11
    mov w23, w0
    area x5, RAW_X
    address w1, w0, 4096
    lsr w1, w1, #3
    mov w0, #0
1:
    str x0, [x5], #8
    subs x1, x1, #1
    b.ne 1b
    area x5, RAW_X+2048
    mov w20, #0
Lcross_support_row:
    mov w19, #0
Lcross_support_word:
    ldr x0, [x21, x19]
    cmp x0, #0
    b.eq Lcross_support_next
Lcross_support_bits:
    rbit x1, x0
    clz x1, x1
    sub x12, x0, #1
    and x0, x0, x12
    add x1, x1, x19, lsl #3
    mul x1, x1, x11
    add x16, x5, x1
    asr w13, w20, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w20
    orr w12, w12, w14
    str w12, [x16]
    cmp x0, #0
    b.ne Lcross_support_bits
Lcross_support_next:
    add w19, w19, #8
    cmp w19, w22
    b.lo Lcross_support_word
    add x21, x21, x22
    add w20, w20, #1
    ldr w13, [x25, #raster_rows]
    cmp w20, w13
    b.lo Lcross_support_row
    mov x21, x5
    mov w22, w11
Lcross_support_done:
    ret
