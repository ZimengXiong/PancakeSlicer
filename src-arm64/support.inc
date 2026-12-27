plan_raster:
    add x16, x25, #model_size
    ldr q0, [x16]
    ldr q2, [x25, #bed_x]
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
    str x0, [x25, #raster_size]
    ldr w1, [x25, #nlayers]
    add w1, w1, #16
    mul x1, x1, x0
    lsl x4, x1, #1
    ldr w12, [x25, #supports]
    cbz w12, Lplan_raster_alloc
    add x4, x4, x1
    add x4, x4, x0
    mov x13, #8192
    add x4, x4, x13
Lplan_raster_alloc:
    mov x19, x1
    invoke map_pages
    ldr x2, [x25, #raster_size]
    add x0, x0, x2, lsl #3
    str x0, [x25, #model_grid]
    add x0, x0, x19
    str x0, [x25, #need_grid]
    add x0, x0, x19
    str x0, [x25, #support_grid]
    add x0, x0, x19
    address x0, x0, 4096
    ldr x1, [x25, #raster_size]
    lsl x1, x1, #3
    sub x0, x0, x1
    str x0, [x25, #low_grid]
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
    cbz w12, Lrasterize_solid
    invoke inner_walls
    str wzr, [x28, #TC.nlines]
    b Lrasterize_grid
Lrasterize_solid:
    add x4, x28, #TC.setN0
    mov w0, #4
    invoke hatch
Lrasterize_grid:
    ldr x5, [x25, #raster_size]
    ldr w0, [x28, #TC.layer]
    mul x5, x5, x0
    ldr x13, [x25, #model_grid]
    add x5, x5, x13
    ldr w23, [x25, #raster_stride]
    area x21, CROSS_SORT
    address x22, x28, LINE_FIRST
    mov w19, #0
    add x16, x24, #cell_inv
    ld1r {v12.2d}, [x16]
    ldr d14, [x25, #raster_x]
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
    movz x17, #0xde00, lsl #0
    movk x17, #0x1e32, lsl #16
    add x16, x16, x17
    ldr w4, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0xef40, lsl #0
    movk x17, #0x1e42, lsl #16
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

.macro merge_row ptr
    ldp q16, q17, [\ptr]
    ldur q18, [\ptr, #-8]
    ldur q19, [\ptr, #24]
    orr v0.16b, v0.16b, v16.16b
    orr v1.16b, v1.16b, v17.16b
    orr v2.16b, v2.16b, v18.16b
    orr v3.16b, v3.16b, v19.16b
.endm

.macro expand_bits n
    ushr v16.2d, v2.2d, #(64-\n)
    ushr v17.2d, v4.2d, #(64-\n)
    shl v18.2d, v4.2d, #(64-\n)
    shl v19.2d, v3.2d, #(64-\n)
    sli v16.2d, v0.2d, #\n
    sli v17.2d, v1.2d, #\n
    sri v18.2d, v0.2d, #\n
    sri v19.2d, v1.2d, #\n
    orr v16.16b, v16.16b, v18.16b
    orr v17.16b, v17.16b, v19.16b
    orr v20.16b, v20.16b, v16.16b
    orr v21.16b, v21.16b, v17.16b
.endm

box_5:
    mov w13, #5
    b Ldilate
exclude_model:
    mov x11, x4
    ldr w13, [x25, #rib_clearance]
    cmp w13, #3
    b.hs box_5
    mov w13, #3
    b Ldilate
box_2:
    mov w13, #2
    b Ldilate
box_1:
    mov w13, #1
Ldilate:
    mov x0, x11
    ldp q0, q1, [x0]
    ldur q2, [x0, #-8]
    ldur q3, [x0, #24]
    mov x1, x0
    mov w14, w13
Lmerge_rows:
    add x0, x0, x23
    sub x1, x1, x23
    merge_row x0
    merge_row x1
    subs w14, w14, #1
    b.ne Lmerge_rows
    ext v4.16b, v0.16b, v1.16b, #8
    mov v20.16b, v0.16b
    mov v21.16b, v1.16b
    expand_bits 1
    cmp w13, #2
    b.lo Ldilated
    expand_bits 2
    b.eq Ldilated
    expand_bits 3
    cmp w13, #3
    b.eq Ldilated
    expand_bits 4
    expand_bits 5
Ldilated:
    ret

phase_need:
    mov x15, x30
    ldr w23, [x25, #raster_stride]
    ldr x22, [x25, #raster_size]
Lphase_need_claim:
    mov w0, #1
    add x16, x25, #next_need
    ldaddal w0, w0, [x16]
    add w0, w0, #1
    ldr w13, [x25, #nlayers]
    cmp w0, w13
    b.hs Lphase_need_done
    mul x0, x0, x22
    ldr x4, [x25, #model_grid]
    ldr x5, [x25, #need_grid]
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
    mov x11, x2
    bl box_1
    ldp q28, q29, [x4]
    orr v20.16b, v20.16b, v28.16b
    orr v21.16b, v21.16b, v29.16b
    add x2, x2, #32
    b Lphase_need_write
Lphase_need_pitch:
    ldr w12, [x25, #height_um]
    cmp w12, #300
    b.lo Lphase_need_standard
    mov x11, x4
    bl box_2
    b Lphase_need_write
Lphase_need_standard:
    mov x11, x4
    bl box_1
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
    cbnz x21, Lphase_need_fine
    b Lphase_need_pitch
Lphase_need_done:
    ret x15

phase_columns:
    mov x15, x30
    ldr w23, [x25, #raster_stride]
    ldr x22, [x25, #raster_size]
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
    ldr x4, [x25, #model_grid]
    add x4, x4, x0
    ldr x5, [x25, #need_grid]
    add x5, x5, x0
    add x5, x5, x21
    ldr x2, [x25, #support_grid]
    add x2, x2, x0
    movi v10.2d, #0
    movi v11.2d, #0
Lphase_columns_down:
    sub x4, x4, x22
    sub x2, x2, x22
    mov x11, x5
    bl box_5
    mov v12.16b, v20.16b
    mov v13.16b, v21.16b
    orr v10.16b, v10.16b, v20.16b
    orr v11.16b, v11.16b, v21.16b
    sub x5, x5, x22
    orr v28.16b, v10.16b, v11.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cbz w12, Lphase_columns_next
    bl exclude_model
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
    mov x8, x4
    mov x9, x4
    ldr w10, [x25, #gap_steps]
Lphase_columns_gap:
    add x8, x8, x22
    sub x9, x9, x22
    mov x11, x8
    bl box_2
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
    ldr w12, [x25, #gap_steps]
    cmp w12, #1
    b.ne Lphase_columns_fullgap
    mov x11, x9
    bl box_2
    bic v20.16b, v20.16b, v12.16b
    bic v21.16b, v21.16b, v13.16b
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
    b Lphase_columns_tight
Lphase_columns_fullgap:
    mov x11, x9
    bl box_2
    bic v10.16b, v10.16b, v20.16b
    bic v11.16b, v11.16b, v21.16b
Lphase_columns_tight:
    subs w10, w10, #1
    b.ne Lphase_columns_gap
    stp q10, q11, [x2]
Lphase_columns_next:
    subs w20, w20, #1
    b.ne Lphase_columns_down
    ldr x5, [x25, #need_grid]
    add x5, x5, x19
    add x5, x5, x22
    mov x11, x5
    bl box_2
    mov v8.16b, v20.16b
    mov v9.16b, v21.16b
    bl exclude_model
    bic v8.16b, v8.16b, v20.16b
    bic v9.16b, v9.16b, v21.16b
    bic v10.16b, v10.16b, v8.16b
    bic v11.16b, v11.16b, v9.16b
    stp q10, q11, [x2]
    ldr x0, [x25, #low_grid]
    add x16, x0, x19
    stp q8, q9, [x16]
    b Lphase_columns_claim
Lphase_columns_done:
    ret x15

ground_columns:
    mov x15, x30
    ldr w12, [x25, #supports]
    cbz w12, Lground_columns_done
    ldr w23, [x25, #raster_stride]
    ldr x22, [x25, #raster_size]
    ldr x4, [x25, #support_grid]
    ldr x5, [x25, #model_grid]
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
    cbz w12, Lground_columns_next
    mov x11, x4
    bl box_1
    mov v12.16b, v20.16b
    mov v13.16b, v21.16b
    mov x11, x5
    bl box_1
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
    ret x15

phase_ribs:
    mov w0, #1
    add x16, x25, #next_rib
    ldaddal w0, w0, [x16]
    ldr w13, [x25, #nlayers]
    cmp w0, w13
    b.hs Lphase_ribs_done
    str w0, [x28, #TC.layer]
    mov w14, #136
    mul w19, w0, w14
    ldr x13, [x25, #layers]
    add x19, x19, x13
    ldr x2, [x28, #TC.persist]
    str x2, [x19, #LAYER.ribs]
    str x19, [sp, #-16]!
    ldr x23, [x25, #raster_size]
    mul x0, x0, x23
    ldr x13, [x25, #support_grid]
    add x0, x0, x13
    mov x21, x0
    ldr w22, [x25, #raster_stride]
    ldr w0, [x25, #raster_rows]
    str w0, [x28, #TC.rows]
    str wzr, [x28, #TC.turned]
    ldr w0, [x25, #rib_pitch]
    str w0, [x28, #TC.rib_pitch]
    ldr w12, [x28, #TC.layer]
    cbnz w12, Lphase_ribs_normal
    ldr d0, [x25, #width_inner]
    ldr d29, [x25, #first_loss]
    fsub d0, d0, d29
    ldr d29, [x24, #units]
    fmul d0, d0, d29
    fcvtns w0, d0
    str w0, [x28, #TC.rib_pitch]
    str x21, [sp, #-16]!
    ldr x21, [x25, #low_grid]
    mov w13, #14
    str w13, [x28, #TC.rib_kind]
    invoke Lphase_ribs_rows
    ldr x21, [sp], #16
Lphase_ribs_normal:
    ldr w12, [x28, #TC.layer]
    mov w13, #1
    tst w12, w13
    b.eq Lphase_ribs_along
    invoke cross_support
Lphase_ribs_along:
    mov w13, #10
    str w13, [x28, #TC.rib_kind]
    invoke Lphase_ribs_rows
    mov w13, #9
    str w13, [x28, #TC.rib_kind]
    ldr w12, [x28, #TC.layer]
    cbz w12, Lphase_ribs_base
    ldr w13, [x28, #TC.rib_pitch]
    lsl w0, w13, #1
    str w0, [x28, #TC.rib_pitch]
Lphase_ribs_base:
    invoke Lphase_ribs_rows
    ldr x19, [sp], #16
    ldr x0, [x28, #TC.persist]
    str x0, [x19, #LAYER.limit]
    b phase_ribs
Lphase_ribs_rows:
    str wzr, [x28, #TC.rib_row]
    str wzr, [x28, #TC.light]
Lphase_ribs_row:
    ldr w0, [x28, #TC.rib_row]
    mov w13, #10000
    add w0, w0, w13
    mov w2, #0
    mov w1, #20000
    udiv w12, w0, w1
    msub w2, w12, w1, w0
    mov w0, w12
    mov w20, w0
    ldr w13, [x28, #TC.rows]
    cmp w20, w13
    b.hs Lphase_ribs_done
    mul x0, x0, x22
    add x9, x21, x0
    add x8, x9, x22
    mov w19, #0
    mov w10, #0
Lphase_ribs_word:
    ldr x0, [x9]
    ldr w11, [x28, #TC.rib_kind]
    cbz x0, Lphase_ribs_scan
    cmp w11, #14
    b.eq Lphase_ribs_scan
    ldr x1, [x9, x23]
    ldr w12, [x28, #TC.turned]
    cbnz w12, Lphase_ribs_mask
    add x16, x9, x23, lsl #1
    ldr x13, [x16]
    and x1, x1, x13
Lphase_ribs_mask:
    cmp w11, #9
    b.eq Lphase_ribs_body
    bic x0, x0, x1
    b Lphase_ribs_scan
Lphase_ribs_body:
    and x0, x0, x1
Lphase_ribs_scan:
    cbnz w10, Lphase_ribs_continue
Lphase_ribs_find:
    cbz x0, Lphase_ribs_next
    rbit x1, x0
    clz x1, x1
    add w10, w19, w1
    mov x2, #-1
    mov x12, #-1
    lsl x12, x12, x1
    cmp x1, #64
    csel x12, x12, xzr, lo
    bic x2, x2, x12
    orr x0, x0, x2
Lphase_ribs_continue:
    mvn x0, x0
    cbz x0, Lphase_ribs_next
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
    invoke Lphase_ribs_line
    ldr x11, [sp], #16
    ldr x9, [sp], #16
    ldr x8, [sp], #16
    ldr x0, [sp], #16
    mov w10, #0
    b Lphase_ribs_find
Lphase_ribs_next:
    add w19, w19, #64
    add x9, x9, #8
    cmp x9, x8
    b.lo Lphase_ribs_word
    ldr w0, [x28, #TC.rib_pitch]
    ldr w12, [x28, #TC.rib_row]
    add w12, w12, w0
    str w12, [x28, #TC.rib_row]
    ldr w12, [x28, #TC.light]
    mov w13, #1
    eor w12, w12, w13
    str w12, [x28, #TC.light]
    b Lphase_ribs_row
Lphase_ribs_done:
    ret
Lphase_ribs_line:
    sub w2, w2, w10
    cmp w2, #3
    b.lo Lphase_ribs_done
    ldr w12, [x28, #TC.rib_kind]
    cmp w12, #9
    b.ne Lphase_ribs_valid
    cmp w2, #6
    b.lo Lphase_ribs_done
    ldr w12, [x28, #TC.layer]
    cbz w12, Lphase_ribs_valid
    ldr w12, [x28, #TC.light]
    cbz w12, Lphase_ribs_valid
    lsr w0, w2, #1
    add w0, w0, w10
    str x2, [sp, #-16]!
    str x0, [sp, #-16]!
    ldr w0, [x28, #TC.rib_pitch]
    mov w13, #10000
    add w0, w0, w13
    mov w2, #0
    mov w1, #20000
    udiv w12, w0, w1
    msub w2, w12, w1, w0
    mov w0, w12
    mov w1, w20
    sub w1, w1, w0
    mul w1, w1, w22
    mov w4, w20
    add w4, w4, w0
    mul w4, w4, w22
    ldr x0, [sp], #16
    ldr x2, [sp], #16
    add x16, x21, x1
    asr w13, w0, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    and w12, w12, w14
    cbz w12, Lphase_ribs_valid
    add x16, x21, x4
    asr w13, w0, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    and w12, w12, w14
    cbnz w12, Lphase_ribs_done
Lphase_ribs_valid:
    ldr w12, [x28, #TC.turned]
    cbnz w12, Lphase_ribs_across
Lphase_ribs_emit:
    ldr w13, [x25, #raster_x]
    add w10, w10, w13
    add w2, w2, w10
    sub w2, w2, #1
    mov w14, #20000
    mul w10, w10, w14
    mov w14, #20000
    mul w2, w2, w14
    ldr w13, [x25, #raster_y]
    mov w14, #20000
    mul w1, w13, w14
    ldr w13, [x28, #TC.rib_row]
    add w1, w1, w13
    ldr w0, [x25, #bed_limit]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w2, w0
    csel w2, w0, w2, gt
    ldr w0, [x25, #support_margin]
    cmp w10, w0
    csel w10, w0, w10, lt
    cmp w2, w10
    b.le Lphase_ribs_done
    cmp w1, w0
    b.lt Lphase_ribs_done
    ldr w0, [x25, #bed_limit + 4]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w1, w0
    b.gt Lphase_ribs_done
    b Lphase_ribs_path
Lphase_ribs_across:
    ldr w13, [x25, #raster_y]
    add w10, w10, w13
    add w2, w2, w10
    sub w2, w2, #1
    mov w14, #20000
    mul w10, w10, w14
    mov w14, #20000
    mul w2, w2, w14
    ldr w13, [x25, #raster_x]
    mov w14, #20000
    mul w1, w13, w14
    ldr w13, [x28, #TC.rib_row]
    add w1, w1, w13
    ldr w0, [x25, #bed_limit + 4]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w2, w0
    csel w2, w0, w2, gt
    ldr w0, [x25, #support_margin]
    cmp w10, w0
    csel w10, w0, w10, lt
    cmp w2, w10
    b.le Lphase_ribs_done
    cmp w1, w0
    b.lt Lphase_ribs_done
    ldr w0, [x25, #bed_limit]
    ldr w13, [x25, #support_margin]
    sub w0, w0, w13
    cmp w1, w0
    b.gt Lphase_ribs_done
Lphase_ribs_path:
    ldr x4, [x28, #TC.persist]
    mov x0, x4
    sub x0, x0, x28
    movz x5, #0xfff0, lsl #0
    movk x5, #0x22df, lsl #16
    movk x5, #0x1, lsl #32
    cmp x0, x5
    b.hi too_complex
    str w10, [x4]
    str w2, [x4, #4]
    str w1, [x4, #8]
    str w11, [x4, #12]
    ldr x12, [x28, #TC.persist]
    add x12, x12, #16
    str x12, [x28, #TC.persist]
    ret

cross_support:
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
    lsl w1, w0, #1
    address w1, w1, 4096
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
    cbz x0, Lcross_support_next
Lcross_support_bits:
    rbit x1, x0
    clz x1, x1
    mov w9, w1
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
    ldr x2, [x25, #raster_size]
    add x4, x21, x19
    ldr x8, [x4, x2]
    add x16, x4, x2, lsl #1
    ldr x13, [x16]
    and x8, x8, x13
    mov x14, #1
    lsl x14, x14, x9
    and x12, x8, x14
    cbz x12, Lcross_support_bit_done
    add x1, x1, x23
    add x16, x5, x1
    asr w13, w20, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w20
    orr w12, w12, w14
    str w12, [x16]
Lcross_support_bit_done:
    cbnz x0, Lcross_support_bits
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

ground_ribs:
    ldr x21, [x25, #layers]
    mov w20, #1
    ldr w22, [x25, #rib_reach]
Lground_ribs_layer:
    ldr w13, [x25, #nlayers]
    cmp w20, w13
    b.hs Lground_ribs_done
    add x21, x21, #136
    ldr x23, [x21, #LAYER.ribs]
    mov x19, x23
Lground_ribs_rib:
    ldr x13, [x21, #LAYER.limit]
    cmp x19, x13
    b.hs Lground_ribs_next
    ldr w12, [x25, #gap_steps]
    cmp w12, #1
    b.ne Lground_ribs_ground
    ldr w10, [x19, #8]
    mov w0, w20
    sub w0, w0, #1
    invoke Lground_ribs_project
    ldr w8, [x25, #raster_stride]
    lsl w8, w8, #3
Lground_ribs_near:
    sub w2, w0, #2
    sub w2, w2, w8
    sub w2, w2, w8
    mov w9, #5
Lground_ribs_row:
    lsr w10, w2, #3
    mov w11, w2
    mov w13, #7
    and w11, w11, w13
    ldrh w10, [x5, x10]
    lsr w10, w10, w11
    mov w13, #31
    tst w10, w13
    b.ne Lground_ribs_foot
    add w2, w2, w8
    subs w9, w9, #1
    b.ne Lground_ribs_row
    add w0, w0, w4
    cmp w0, w1
    b.le Lground_ribs_near
    b Lground_ribs_ground
Lground_ribs_foot:
    mov w13, #13
    str w13, [x19, #12]
    b Lground_ribs_keep
Lground_ribs_ground:
    ldr w8, [x19]
    ldr w9, [x19, #4]
    ldr w10, [x19, #8]
    sub w8, w8, w22
    add w9, w9, w22
    ldr x4, [x21, #-16]
Lground_ribs_scan:
    ldr x13, [x21, #-8]
    cmp x4, x13
    b.hs Lground_ribs_model
    ldr w0, [x4, #8]
    cmp w0, w8
    b.lt Lground_ribs_skip
    cmp w0, w9
    b.gt Lground_ribs_skip
    ldr w0, [x4]
    sub w0, w0, w22
    cmp w10, w0
    b.lt Lground_ribs_skip
    ldr w0, [x4, #4]
    add w0, w0, w22
    cmp w10, w0
    b.gt Lground_ribs_skip
    ldr w12, [x4, #12]
    cmp w12, #14
    b.ne Lground_ribs_keep
Lground_ribs_skip:
    add x4, x4, #16
    b Lground_ribs_scan
Lground_ribs_model:
    mov w0, w20
    ldr w13, [x25, #gap_steps]
    sub w0, w0, w13
    subs w0, w0, #1
    b.mi Lground_ribs_drop
    invoke Lground_ribs_project
Lground_ribs_point:
    asr w13, w0, #5
    add x16, x5, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    and w12, w12, w14
    cbnz w12, Lground_ribs_keep
    add w0, w0, w4
    cmp w0, w1
    b.le Lground_ribs_point
    b Lground_ribs_drop
Lground_ribs_project:
    ldr x13, [x25, #raster_size]
    mul x0, x0, x13
    ldr x13, [x25, #model_grid]
    add x0, x0, x13
    mov x5, x0
    add x16, x24, #cell_inv
    ld1r {v0.2d}, [x16]
    ldr d2, [x19]
    ins v2.s[2], w10
    sxtl2 v3.2d, v2.4s
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    mov v1.16b, v0.16b
    fmul v2.2d, v2.2d, v0.2d
    fmul v3.2d, v3.2d, v1.2d
    fcvtns v2.2d, v2.2d
    xtn v2.2s, v2.2d
    fcvtns v3.2d, v3.2d
    xtn2 v2.4s, v3.2d
    fmov w0, s2
    umov w1, v2.s[1]
    umov w2, v2.s[2]
    ldr w4, [x25, #raster_stride]
    lsl w4, w4, #3
    mov w13, #1
    tst w20, w13
    b.ne Lground_ribs_across
    ldr w13, [x25, #raster_y]
    sub w2, w2, w13
    mul w2, w2, w4
    ldr w13, [x25, #raster_x]
    sub w2, w2, w13
    add w0, w0, w2
    add w1, w1, w2
    mov w4, #1
    ret
Lground_ribs_across:
    ldr w13, [x25, #raster_x]
    sub w2, w2, w13
    ldr w13, [x25, #raster_y]
    sub w0, w0, w13
    ldr w13, [x25, #raster_y]
    sub w1, w1, w13
    mul w0, w0, w4
    mul w1, w1, w4
    add w0, w0, w2
    add w1, w1, w2
    ret
Lground_ribs_drop:
    add x19, x19, #16
    b Lground_ribs_rib
Lground_ribs_keep:
    ldr q0, [x19]
    str q0, [x23]
    add x23, x23, #16
    b Lground_ribs_drop
Lground_ribs_next:
    str x23, [x21, #LAYER.limit]
    add w20, w20, #1
    b Lground_ribs_layer
Lground_ribs_done:
    ret

support_paths:
    ldr w12, [x25, #supports]
    cbz w12, Lsupport_paths_done
    ldr w0, [x28, #TC.layer]
    mov w14, #136
    mul w0, w0, w14
    ldr x13, [x25, #layers]
    add x0, x0, x13
    ldr x19, [x0, #LAYER.ribs]
    ldr x20, [x0, #LAYER.limit]
    area x21, PV_X
    area x22, PV_Y
    ldr w12, [x28, #TC.layer]
    mov w13, #1
    tst w12, w13
    b.eq Lsupport_paths_rib
    mov x12, x21
    mov x21, x22
    mov x22, x12
Lsupport_paths_rib:
    cmp x19, x20
    b.hs Lsupport_paths_done
    ldr w4, [x28, #TC.npoint]
    ldr w1, [x19, #12]
    mov w2, w4
    mov w23, #0
Lsupport_paths_append:
    movz w13, #0x1c, lsl #16
    cmp w2, w13
    b.hs too_complex
    ldr w0, [x19, x23, lsl #2]
    str w0, [x21, x2, lsl #2]
    mov w13, #1
    eor w23, w23, w13
    ldr w0, [x19, x23, lsl #2]
    add x16, x21, x2, lsl #2
    str w0, [x16, #4]
    ldr w8, [x19, #8]
    str w8, [x22, x2, lsl #2]
    add x16, x22, x2, lsl #2
    str w8, [x16, #4]
    add w2, w2, #2
    add x19, x19, #16
    cmp x19, x20
    b.hs Lsupport_paths_flush
    ldr w13, [x19, #12]
    cmp w1, w13
    b.ne Lsupport_paths_flush
    ldr w13, [x19, x23, lsl #2]
    cmp w0, w13
    b.ne Lsupport_paths_flush
    ldr w0, [x19, #8]
    sub w0, w0, w8
    ldr w9, [x25, #rib_pitch]
    cmp w1, #9
    b.ne Lsupport_paths_close
    lsl w9, w9, #2
Lsupport_paths_close:
    cmp w0, w9
    b.hi Lsupport_paths_flush
    mov w13, #60000
    cmp w0, w13
    b.ls Lsupport_paths_append
    str x2, [sp, #-16]!
    str x1, [sp, #-16]!
    str x4, [sp, #-16]!
    ldr w0, [x28, #TC.layer]
    ldr x13, [x25, #raster_size]
    mul x0, x0, x13
    ldr x13, [x25, #support_grid]
    add x0, x0, x13
    mov x5, x0
    ldr w0, [x19, x23, lsl #2]
    ldr w2, [x19, #8]
    mov w13, #10000
    sub w2, w2, w13
    mov w13, #10000
    add w8, w8, w13
    fmov s0, w0
    ins v0.s[1], w8
    ins v0.s[2], w2
    sxtl2 v1.2d, v0.4s
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    add x16, x24, #cell_inv
    ld1r {v2.2d}, [x16]
    mov v3.16b, v2.16b
    fmul v0.2d, v0.2d, v2.2d
    fmul v1.2d, v1.2d, v3.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fcvtns v1.2d, v1.2d
    xtn2 v0.4s, v1.2d
    fmov w0, s0
    umov w1, v0.s[1]
    umov w2, v0.s[2]
    ldr w4, [x25, #raster_stride]
    lsl w4, w4, #3
    ldr w12, [x28, #TC.layer]
    mov w13, #1
    tst w12, w13
    b.eq Lsupport_paths_along
    ldr w13, [x25, #raster_y]
    sub w0, w0, w13
    mul w0, w0, w4
    ldr w13, [x25, #raster_x]
    sub w0, w0, w13
    add w1, w1, w0
    add w2, w2, w0
    mov w4, #1
    b Lsupport_paths_test
Lsupport_paths_along:
    ldr w13, [x25, #raster_x]
    sub w0, w0, w13
    ldr w13, [x25, #raster_y]
    sub w1, w1, w13
    ldr w13, [x25, #raster_y]
    sub w2, w2, w13
    mul w1, w1, w4
    mul w2, w2, w4
    add w1, w1, w0
    add w2, w2, w0
Lsupport_paths_test:
    asr w13, w1, #5
    add x16, x5, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w1
    and w12, w12, w14
    cbz w12, Lsupport_paths_blocked
    add w1, w1, w4
    cmp w1, w2
    b.le Lsupport_paths_test
Lsupport_paths_blocked:
    ldr x4, [sp], #16
    ldr x1, [sp], #16
    ldr x2, [sp], #16
    cbnz w12, Lsupport_paths_append
Lsupport_paths_flush:
    sub w2, w2, w4
    ldr d29, [x25, #width_inner]
    fcvt s0, d29
    invoke add_path
    b Lsupport_paths_rib
Lsupport_paths_done:
    ret
