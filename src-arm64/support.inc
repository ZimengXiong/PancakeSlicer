plan_raster:
    ldr w13, [x25, #height_um]
    lsr w0, w13, #1
    add w0, w0, #200
    udiv w0, w0, w13
    str w0, [x25, #gap_steps]
    ldr w12, [x25, #supports]
    cbz w12, Lplan_raster_size
    mul w0, w0, w13
    mov w12, #100
    mul w0, w0, w12
    lsr w2, w0, #1
    mov w12, #26700
    cmp w0, w12
    csel w0, w2, w0, hs
    str w0, [x24, #cell_step]
    scvtf d0, w0
    str d0, [x24, #cell_units]
    fmov d1, #1.0
    fdiv d1, d1, d0
    str d1, [x24, #cell_inv]
    lsr w0, w0, #1
    str w0, [x24, #cell_half]
    ldr d1, [x25, #width_inner]
    ldr d2, [x24, #units]
    fmul d1, d1, d2
    fdiv d1, d1, d0
    fcvtns w0, d1
    str w0, [x25, #rib_clearance]
Lplan_raster_size:
    add x16, x25, #model_size
    ldr q0, [x16]
    add x16, x25, #bed_x
    ldr q2, [x16]
    fsub v2.2d, v2.2d, v0.2d
    ldr q29, [x24, #half]
    fmul v2.2d, v2.2d, v29.2d
    ldr d4, [x24, #units]
    ldr d5, [x24, #cell_units]
    fdiv d4, d4, d5
    dup v4.2d, v4.d[0]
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
    ldr w12, [x25, #supports]
    cbnz w12, Lplan_raster_full
    ldr w12, [x25, #gap_steps]
    cmp w12, #1
    b.ne Lplan_raster_full
    ldr w12, [x25, #height_um]
    cmp w12, #300
    b.hs Lplan_raster_full
    ldr x0, [x25, #raster_size]
    mov x13, #0x400000
    cmp x0, x13
    b.hi Lplan_raster_full
    ldr w0, [x25, #reach_up]
    ldr w1, [x25, #reach_down]
    add w0, w0, w1
    cmp w0, #MAX_REACH
    b.hi Lplan_raster_full
    ldr x0, [x25, #raster_size]
    add x0, x0, #8, lsl #12
    add x0, x0, #(1 << (SLAB_SHIFT - 12)), lsl #12
    str x0, [x25, #slab_bytes]
    mov w0, #1
    str w0, [x25, #pipelined]
    ret
Lplan_raster_full:
    ldr x0, [x25, #raster_size]
    ldr w1, [x25, #nlayers]
    add w1, w1, #16
    mul x1, x1, x0
    ldr w20, [x25, #ncpus]
    lsl w20, w20, #1
    add w20, w20, #16
    mul x20, x20, x0
    add x4, x1, x20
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
    add x0, x0, x20
    str x0, [x25, #support_grid]
    add x0, x0, x19
    address x0, x0, 4096
    ldr x1, [x25, #raster_size]
    lsl x1, x1, #3
    sub x0, x0, x1
    str x0, [x25, #low_grid]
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
    ldr w0, [x28, #TC.layer]
    ldr x13, [x25, #layers]
    mov w14, #LAYER_size
    umaddl x13, w0, w14, x13
    ldr x5, [x13, #LAYER.raster]
    cbnz x5, Lrasterize_ready
    ldr x5, [x25, #raster_size]
    ldr x14, [x25, #model_grid]
    madd x5, x5, x0, x14
    str x5, [x13, #LAYER.raster]
Lrasterize_ready:
    ldr w23, [x25, #raster_stride]
    lsl w14, w23, #3
    ldr w6, [x25, #raster_x]
    ldr w7, [x25, #raster_y]
    ldr w15, [x25, #raster_rows]
    area x21, CROSS_SORT
    address x22, x28, LINE_FIRST
    mov w19, #0
    ldr d12, [x24, #cell_inv]
    dup v13.2d, v12.d[0]
Lrasterize_row:
    ldr w13, [x28, #TC.nlines]
    cmp w19, w13
    b.hs Lrasterize_edges
    ldr w20, [x28, #TC.jbase]
    add w20, w20, w19
    sub w20, w20, w7
    cmp w20, w15
    b.hs Lrasterize_next
    mul w20, w20, w23
    add x20, x20, x5
    add x16, x22, x19, lsl #2
    ldp w8, w9, [x16]
Lrasterize_pair:
    add w0, w8, #1
    cmp w0, w9
    b.hs Lrasterize_next
    add x16, x21, x8, lsl #2
    ldr d0, [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    fmul v0.2d, v0.2d, v13.2d
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    fmov x0, d0
    lsr x2, x0, #32
    sub w0, w0, w6
    sub w2, w2, w6
    add w8, w8, #2
    cmp w2, w14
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
    cmn w6, #13
    b.lt Lrasterize_walk
    cmn w7, #13
    b.lt Lrasterize_walk
    area x8, PV_X
    area x9, PV_Y
    ldr w1, [x28, #TC.npoint]
    cbz w1, Lrasterize_done
    mov x3, x8
    mov x4, x9
    dup v13.2d, v12.d[0]
    dup v16.4s, w6
    dup v17.4s, w7
    dup v18.4s, w14
    dup v19.4s, w15
    dup v20.4s, w23
    movi v21.4s, #31
    movi v22.4s, #1
    ldr q23, [x24]
Lrasterize_vertices:
    ldr q0, [x3], #16
    ldr q1, [x4], #16
    sshll2 v3.2d, v0.4s, #0
    sshll v2.2d, v0.2s, #0
    sshll2 v5.2d, v1.4s, #0
    sshll v4.2d, v1.2s, #0
    scvtf v2.2d, v2.2d
    scvtf v3.2d, v3.2d
    scvtf v4.2d, v4.2d
    scvtf v5.2d, v5.2d
    fmul v2.2d, v2.2d, v13.2d
    fmul v3.2d, v3.2d, v13.2d
    fmul v4.2d, v4.2d, v13.2d
    fmul v5.2d, v5.2d, v13.2d
    fcvtns v2.2d, v2.2d
    fcvtns v3.2d, v3.2d
    fcvtns v4.2d, v4.2d
    fcvtns v5.2d, v5.2d
    uzp1 v2.4s, v2.4s, v3.4s
    uzp1 v4.4s, v4.4s, v5.4s
    sub v2.4s, v2.4s, v16.4s
    sub v4.4s, v4.4s, v17.4s
    cmhi v6.4s, v18.4s, v2.4s
    cmhi v7.4s, v19.4s, v4.4s
    dup v3.4s, w1
    cmgt v3.4s, v3.4s, v23.4s
    and v6.16b, v6.16b, v7.16b
    and v6.16b, v6.16b, v3.16b
    and v7.16b, v2.16b, v21.16b
    ushl v7.4s, v22.4s, v7.4s
    and v7.16b, v7.16b, v6.16b
    ushr v2.4s, v2.4s, #5
    shl v2.4s, v2.4s, #2
    mla v2.4s, v4.4s, v20.4s
    and v2.16b, v2.16b, v6.16b
    fmov x10, d2
    fmov x12, d7
    umov x11, v2.d[1]
    umov x13, v7.d[1]
    lsr x0, x10, #32
    lsr x2, x12, #32
    ldr w16, [x5, w10, uxtw]
    orr w16, w16, w12
    str w16, [x5, w10, uxtw]
    ldr w16, [x5, x0]
    orr w16, w16, w2
    str w16, [x5, x0]
    lsr x0, x11, #32
    lsr x2, x13, #32
    ldr w16, [x5, w11, uxtw]
    orr w16, w16, w13
    str w16, [x5, w11, uxtw]
    ldr w16, [x5, x0]
    orr w16, w16, w2
    str w16, [x5, x0]
    subs w1, w1, #4
    b.gt Lrasterize_vertices
    address x10, x28, PA_S
    address x11, x28, PA_C
    ldr w22, [x28, #TC.npath]
    mov w21, w14
    ldr q14, [x24, #half]
    fmov s15, w6
    ins v15.s[1], w7
    ldr w12, [x24, #cell_step]
    dup v16.4s, w12
    ldr q17, [x24]
    add x16, x24, #lane_bits
    ldr q18, [x16]
    mov w19, #0
Lrasterize_long_path:
    cmp w19, w22
    b.hs Lrasterize_done
    ldr w4, [x10, x19, lsl #2]
    ldr w20, [x11, x19, lsl #2]
    sub w20, w20, #1
    add w19, w19, #1
    add x3, x8, x4, lsl #2
    add x4, x9, x4, lsl #2
Lrasterize_long:
    ldr q0, [x3]
    ldur q1, [x3, #4]
    ldr q2, [x4]
    ldur q3, [x4, #4]
    dup v4.4s, w20
    sabd v0.4s, v0.4s, v1.4s
    sabd v2.4s, v2.4s, v3.4s
    umax v0.4s, v0.4s, v2.4s
    cmgt v4.4s, v4.4s, v17.4s
    cmhs v0.4s, v0.4s, v16.4s
    and v0.16b, v0.16b, v4.16b
    and v0.16b, v0.16b, v18.16b
    addv s0, v0.4s
    fmov w17, s0
    cbnz w17, Lrasterize_long_edges
Lrasterize_long_next:
    add x3, x3, #16
    add x4, x4, #16
    subs w20, w20, #4
    b.gt Lrasterize_long
    b Lrasterize_long_path
Lrasterize_long_edges:
    rbit w0, w17
    clz w0, w0
    sub w2, w17, #1
    and w17, w17, w2
    add x16, x3, x0, lsl #2
    ldr d0, [x16]
    add x16, x4, x0, lsl #2
    ldr d1, [x16]
    sshll v0.2d, v0.2s, #0
    sshll v1.2d, v1.2s, #0
    scvtf v0.2d, v0.2d
    scvtf v1.2d, v1.2d
    fmul v0.2d, v0.2d, v13.2d
    fmul v1.2d, v1.2d, v13.2d
    zip1 v2.2d, v0.2d, v1.2d
    zip2 v3.2d, v0.2d, v1.2d
    fsub v4.2d, v3.2d, v2.2d
    fabs v6.2d, v4.2d
    fmaxp d6, v6.2d
    fcvtzs w1, d6
    cbz w1, Lrasterize_long_walked
    cmp w1, #1
    b.ne Lrasterize_long_div
    fmul v4.2d, v4.2d, v14.2d
    fadd v2.2d, v2.2d, v4.2d
    fcvtns v0.2d, v2.2d
    xtn v0.2s, v0.2d
    sub v0.2s, v0.2s, v15.2s
    fmov x0, d0
    lsr x2, x0, #32
    cmp w0, w21
    ccmp w2, w15, #2, lo
    b.hs Lrasterize_s1_p2
    umaddl x16, w2, w23, x5
    lsr w13, w0, #5
    mov w14, #1
    lsl w14, w14, w0
    ldr w12, [x16, x13, lsl #2]
    orr w12, w12, w14
    str w12, [x16, x13, lsl #2]
Lrasterize_s1_p2:
    fadd v2.2d, v2.2d, v4.2d
    fcvtns v0.2d, v2.2d
    xtn v0.2s, v0.2d
    sub v0.2s, v0.2s, v15.2s
    fmov x0, d0
    lsr x2, x0, #32
    cmp w0, w21
    ccmp w2, w15, #2, lo
    b.hs Lrasterize_long_walked
    umaddl x16, w2, w23, x5
    lsr w13, w0, #5
    mov w14, #1
    lsl w14, w14, w0
    ldr w12, [x16, x13, lsl #2]
    orr w12, w12, w14
    str w12, [x16, x13, lsl #2]
    b Lrasterize_long_walked
Lrasterize_long_div:
    add w1, w1, #1
    scvtf d6, w1
    dup v6.2d, v6.d[0]
    fdiv v4.2d, v4.2d, v6.2d
    fcvtns v0.2d, v2.2d
    fcvtns v1.2d, v3.2d
    xtn v0.2s, v0.2d
    xtn v1.2s, v1.2d
    sub v0.2s, v0.2s, v15.2s
    sub v1.2s, v1.2s, v15.2s
    sub w12, w21, #2
    sub w13, w15, #2
    fmov x0, d0
    lsr x2, x0, #32
    sub w0, w0, #1
    sub w2, w2, #1
    cmp w0, w12
    ccmp w2, w13, #2, lo
    b.hs Lrasterize_long_point
    fmov x0, d1
    lsr x2, x0, #32
    sub w0, w0, #1
    sub w2, w2, #1
    cmp w0, w12
    ccmp w2, w13, #2, lo
    b.hs Lrasterize_long_point
Lrasterize_long_fast:
    fadd v2.2d, v2.2d, v4.2d
    fcvtns v0.2d, v2.2d
    xtn v0.2s, v0.2d
    sub v0.2s, v0.2s, v15.2s
    fmov x0, d0
    lsr x2, x0, #32
    umaddl x16, w2, w23, x5
    lsr w13, w0, #5
    mov w14, #1
    lsl w14, w14, w0
    ldr w12, [x16, x13, lsl #2]
    orr w12, w12, w14
    str w12, [x16, x13, lsl #2]
    subs w1, w1, #1
    b.ne Lrasterize_long_fast
    b Lrasterize_long_walked
Lrasterize_long_point:
    fadd v2.2d, v2.2d, v4.2d
    fcvtns v0.2d, v2.2d
    xtn v0.2s, v0.2d
    sub v0.2s, v0.2s, v15.2s
    fmov x0, d0
    lsr x2, x0, #32
    cmp w0, w21
    ccmp w2, w15, #2, lo
    b.hs Lrasterize_long_skip
    umaddl x16, w2, w23, x5
    lsr w13, w0, #5
    mov w14, #1
    lsl w14, w14, w0
    ldr w12, [x16, x13, lsl #2]
    orr w12, w12, w14
    str w12, [x16, x13, lsl #2]
Lrasterize_long_skip:
    subs w1, w1, #1
    b.ne Lrasterize_long_point
Lrasterize_long_walked:
    cbnz w17, Lrasterize_long_edges
    b Lrasterize_long_next
Lrasterize_walk:
    area x8, PV_X
    area x9, PV_Y
    area x10, PA_S
    area x11, PA_C
    mov w19, #0
    mov w21, w14
    ldr w22, [x28, #TC.npath]
Lrasterize_path:
    cmp w19, w22
    b.hs Lrasterize_done
    ldr w4, [x10, x19, lsl #2]
    ldr w20, [x11, x19, lsl #2]
    add w20, w20, w4
    add w19, w19, #1
    ldr w0, [x8, x4, lsl #2]
    ldr w2, [x9, x4, lsl #2]
    scvtf d0, w0
    scvtf d1, w2
    fmul d0, d0, d12
    fmul d1, d1, d12
    mov x17, #-1
Lrasterize_edge:
    add w4, w4, #1
    ldr w0, [x8, x4, lsl #2]
    ldr w2, [x9, x4, lsl #2]
    scvtf d2, w0
    scvtf d3, w2
    fmul d2, d2, d12
    fmul d3, d3, d12
    fsub d4, d2, d0
    fsub d5, d3, d1
    fabs d6, d4
    fabs d7, d5
    fmaxnm d6, d6, d7
    fcvtzs w1, d6
    cbz w1, Lrasterize_step1
    add w1, w1, #1
    scvtf d6, w1
    fdiv d4, d4, d6
    fdiv d5, d5, d6
    add w1, w1, #1
    b Lrasterize_point
Lrasterize_step1:
    mov w1, #2
Lrasterize_point:
    fcvtns w0, d0
    fcvtns w2, d1
    sub w0, w0, w6
    sub w2, w2, w7
    cmp w0, w21
    b.hs Lrasterize_skip
    cmp w2, w15
    b.hs Lrasterize_skip
    orr x13, x2, x0, lsl #32
    cmp x13, x17
    b.eq Lrasterize_skip
    mov x17, x13
    mul w2, w2, w23
    add x16, x5, x2
    lsr w13, w0, #5
    add x16, x16, x13, lsl #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    orr w12, w12, w14
    str w12, [x16]
Lrasterize_skip:
    fadd d0, d0, d4
    fadd d1, d1, d5
    subs w1, w1, #1
    b.ne Lrasterize_point
    fmov d0, d2
    fmov d1, d3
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
    b.lo box_2
    b.hi box_5
    ldr w12, [x24, #cell_step]
    mov w14, #18000
    cmp w12, w14
    b.hs box_5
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

need_layer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    ldr w0, [x28, #TC.layer]
    cbz w0, Lneed_layer_done
    ldr w23, [x25, #raster_stride]
    ldr x22, [x25, #raster_size]
    mov w14, #LAYER_size
    ldr x13, [x25, #layers]
    umaddl x14, w0, w14, x13
    ldr x6, [x14, #LAYER.raster]
    ldr x4, [x14, #(LAYER.raster - LAYER_size)]
    mov x19, x22
    str wzr, [x14, #LAYER.bdir]
Lneed_layer_scan0:
    ldp q26, q27, [x6], #32
    orr v30.16b, v26.16b, v27.16b
    umaxp v30.4s, v30.4s, v30.4s
    fmov x12, d30
    cbz x12, Lneed_layer_scan0_next
    ldp q28, q29, [x4]
    bic v28.16b, v26.16b, v28.16b
    bic v29.16b, v27.16b, v29.16b
    orr v30.16b, v28.16b, v29.16b
    umaxp v30.4s, v30.4s, v30.4s
    fmov x12, d30
    cbz x12, Lneed_layer_scan0_next
    mov x11, x4
    bl box_1
    bic v6.16b, v26.16b, v20.16b
    bic v7.16b, v27.16b, v21.16b
    orr v30.16b, v6.16b, v7.16b
    umaxp v30.4s, v30.4s, v30.4s
    fmov x12, d30
    cbz x12, Lneed_layer_scan0_next
    mov x20, x19
    area x15, UX
    add x15, x15, #16384
    sub x5, x15, x19
    ldr x12, [x25, #raster_size]
    add x5, x5, x12
    stp q6, q7, [x5]
    add x5, x5, #32
    add x4, x4, #32
    subs x19, x19, #32
    b.eq Lneed_layer_pad
    movi v25.2d, #0
    b Lneed_layer_std_fly
Lneed_layer_scan0_next:
    add x4, x4, #32
    subs x19, x19, #32
    b.ne Lneed_layer_scan0
    b Lneed_layer_done
Lneed_layer_std_fly:
    ldp q26, q27, [x6], #32
    orr v30.16b, v26.16b, v27.16b
    umaxp v30.4s, v30.4s, v30.4s
    fmov x12, d30
    cbz x12, Lneed_layer_fly_zero
    ldp q28, q29, [x4]
    bic v28.16b, v26.16b, v28.16b
    bic v29.16b, v27.16b, v29.16b
    orr v30.16b, v28.16b, v29.16b
    umaxp v30.4s, v30.4s, v30.4s
    fmov x12, d30
    cbz x12, Lneed_layer_fly_zero
    mov x11, x4
    bl box_1
    bic v6.16b, v26.16b, v20.16b
    bic v7.16b, v27.16b, v21.16b
    orr v30.16b, v6.16b, v7.16b
    umaxp v30.4s, v30.4s, v30.4s
    fmov x12, d30
    cbz x12, Lneed_layer_fly_zero
    stp q6, q7, [x5], #32
    b Lneed_layer_fly_next
Lneed_layer_fly_zero:
    stp q25, q25, [x5], #32
Lneed_layer_fly_next:
    add x4, x4, #32
    subs x19, x19, #32
    b.ne Lneed_layer_std_fly
Lneed_layer_pad:
    movi v25.2d, #0
    add x2, x23, x23
1:
    str q25, [x5], #16
    subs x2, x2, #16
    b.gt 1b
    ldr x1, [x25, #raster_size]
    add x0, x15, x1
    sub x0, x0, x20
    mov x1, x20
    bl bridge_score
    ldr w0, [x28, #TC.layer]
    ldr x1, [x25, #layers]
    add x1, x1, x0, lsl #8
    add w22, w22, #1
    str w22, [x1, #LAYER.bdir]
Lneed_layer_done:
    ldp x29, x30, [sp], #16
    ret

phase_need:
    mov x15, x30
    ldr w23, [x25, #raster_stride]
    ldr x22, [x25, #raster_size]
    area x8, EV_T
Lphase_need_claim:
    mov w10, #1
    add x16, x25, #next_need
    ldaddal w10, w10, [x16]
    add w10, w10, #1
    ldr w13, [x25, #nlayers]
    cmp w10, w13
    b.hs Lphase_need_done
    ldr w0, [x28, #TC.tid]
    lsl w0, w0, #1
    add w0, w0, #4
    cmp w10, #1
    csel w0, w10, w0, eq
    ldr x7, [x25, #need_grid]
    madd x7, x0, x22, x7
    ldr x4, [x25, #model_grid]
    madd x6, x10, x22, x4
    sub x4, x6, x22
    ldr w21, [x25, #gap_steps]
    msub x2, x21, x22, x6
    mov w9, #0
    mov x19, #0
    ldr w20, [x25, #height_um]
    ldr w12, [x25, #supports]
    mov w0, #267
    mov w1, #300
    cmp w12, #0
    csel w0, w0, w1, ne
    cmp w20, w0
    cset w20, hs
Lphase_need_block:
    add x16, x6, x19
    ldp q6, q7, [x16]
    add x16, x4, x19
    ldp q28, q29, [x16]
    bic v6.16b, v6.16b, v28.16b
    bic v7.16b, v7.16b, v29.16b
    orr v28.16b, v6.16b, v7.16b
    umaxp v28.4s, v28.4s, v28.4s
    fmov x12, d28
    cbz x12, Lphase_need_next
    add x11, x2, x19
    cbnz w20, Lphase_need_thick
    bl box_1
    b Lphase_need_write
Lphase_need_thick:
    bl box_2
Lphase_need_write:
    bic v6.16b, v6.16b, v20.16b
    bic v7.16b, v7.16b, v21.16b
    orr v28.16b, v6.16b, v7.16b
    umaxp v28.4s, v28.4s, v28.4s
    fmov x12, d28
    cbz x12, Lphase_need_next
    add x16, x7, x19
    stp q6, q7, [x16]
    str w19, [x8, x9, lsl #2]
    add w9, w9, #1
Lphase_need_next:
    add x19, x19, #32
    cmp x19, x22
    b.lo Lphase_need_block
    cbz w9, Lphase_need_claim
    ldr w0, [x8]
    add x16, x8, x9, lsl #2
    ldur w1, [x16, #-4]
    sub w1, w1, w0
    add w1, w1, #32
    add x0, x7, x0
    bl bridge_score
    ldr x1, [x25, #layers]
    add x1, x1, x10, lsl #8
    add w22, w22, #1
    str w22, [x1, #LAYER.bdir]
    ldr x22, [x25, #raster_size]
    cmp w10, #1
    b.eq Lphase_need_claim
    ldr w0, [x25, #supports]
    cbz w0, Lphase_need_clean
    sub w0, w10, #1
    subs w0, w0, w21
    b.mi Lphase_need_clean
    ldr x5, [x25, #support_grid]
    madd x5, x0, x22, x5
    ldr w0, [x1, #LAYER.nc]
    ldur w12, [x1, #(LAYER.nc - LAYER_size)]
    cmp w0, w12
    b.hs Lphase_need_open
    mov x3, x6
    sub x4, x6, x22
    mov x19, #0
Lphase_need_border:
    add x11, x7, x19
    bl box_1
    add x16, x3, x19
    ldp q6, q7, [x16]
    bic v6.16b, v20.16b, v6.16b
    bic v7.16b, v21.16b, v7.16b
    orr v28.16b, v6.16b, v7.16b
    umaxp v28.4s, v28.4s, v28.4s
    fmov x12, d28
    cbz x12, Lphase_need_next_border
    add x11, x4, x19
    mov w13, #3
    bl Ldilate
    bic v6.16b, v6.16b, v20.16b
    bic v7.16b, v7.16b, v21.16b
    orr v28.16b, v6.16b, v7.16b
    umaxp v28.4s, v28.4s, v28.4s
    fmov x12, d28
    cbnz x12, Lphase_need_open
Lphase_need_next_border:
    add x19, x19, #32
    cmp x19, x22
    b.lo Lphase_need_border
    b Lphase_need_expand
Lphase_need_open:
    mov x3, #0
Lphase_need_expand:
    add w6, w23, w23, lsl #2
    add w6, w6, #39
    and w6, w6, #-32
    mov w19, #0
    mov w20, #0
Lphase_need_interval:
    ldr w0, [x8, x20, lsl #2]
    sub w1, w0, w6
    cmp w1, w19
    csel w19, w1, w19, gt
    add w2, w0, w6
    add w2, w2, #32
    cmp w2, w22
    csel w2, w2, w22, lo
    cmp w19, w2
    b.hs Lphase_need_advance
Lphase_need_seed:
    add x11, x7, x19
    bl box_5
    orr v28.16b, v20.16b, v21.16b
    umaxp v28.4s, v28.4s, v28.4s
    fmov x12, d28
    cbz x12, Lphase_need_empty
    cbz x3, Lphase_need_store
    mov v6.16b, v20.16b
    mov v7.16b, v21.16b
    add x11, x3, x19
    bl box_2
    and v20.16b, v20.16b, v6.16b
    and v21.16b, v21.16b, v7.16b
Lphase_need_store:
    add x16, x5, x19
    stp q20, q21, [x16]
Lphase_need_empty:
    add w19, w19, #32
    cmp w19, w2
    b.lo Lphase_need_seed
Lphase_need_advance:
    add w20, w20, #1
    cmp w20, w9
    b.lo Lphase_need_interval
Lphase_need_clean:
    movi v0.2d, #0
Lphase_need_clear:
    sub w9, w9, #1
    ldr w0, [x8, x9, lsl #2]
    add x16, x7, x0
    stp q0, q0, [x16]
    cbnz w9, Lphase_need_clear
    b Lphase_need_claim
Lphase_need_done:
    ret x15

phase_columns:
    mov x15, x30
    ldr w23, [x25, #raster_stride]
    ldr x22, [x25, #raster_size]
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
    ldr x2, [x25, #support_grid]
    add x2, x2, x0
    movi v10.2d, #0
    movi v11.2d, #0
Lphase_columns_down:
    sub x4, x4, x22
    sub x2, x2, x22
    ldp q12, q13, [x2]
    orr v10.16b, v10.16b, v12.16b
    orr v11.16b, v11.16b, v13.16b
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
    mov w14, #LAYER_size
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
    mov w12, #0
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
    invoke Lphase_ribs_recess
    ldr x19, [sp], #16
    ldr x0, [x28, #TC.persist]
    str x0, [x19, #LAYER.limit]
    ldr x1, [x19, #LAYER.ribs]
    cmp x1, x0
    b.eq phase_ribs
    ldr w12, [x1, #12]
    cmp w12, #14
    b.hs Lphase_ribs_count_low
    ldur w12, [x0, #-4]
    cmp w12, #14
    b.lo Lphase_contacts
Lphase_ribs_count_low:
    mov w0, #1
    add x16, x25, #low_layer
    ldaddal w0, wzr, [x16]
Lphase_contacts:
    ldr w12, [x25, #gap_steps]
    cmp w12, #1
    b.ne phase_ribs
    ldr w20, [x28, #TC.layer]
    cbz w20, phase_ribs
    mov x21, x19
    ldr x19, [x21, #LAYER.ribs]
    ldr x22, [x21, #LAYER.limit]
    ldr w8, [x25, #raster_stride]
    lsl w8, w8, #3
    ldr w14, [x24, #cell_step]
    ldr w12, [x25, #support_margin]
    cmp w14, w12
    csetm x23, lo
Lphase_contact:
    ldp w10, w12, [x19, #8]
    cmp w12, #14
    b.hs phase_ribs
    sub w0, w20, #1
    invoke Lground_ribs_project
    umov w13, v2.s[2]
    mul w13, w13, w14
    cmp w10, w13
    cset w3, lo
    and w3, w3, w23
    sub w0, w0, #1
    sub w0, w0, w8
    cmp w4, #1
    b.eq Lphase_contact_wide
    sub w0, w0, w3
    sub w1, w1, #1
    add w1, w1, w8
    sub w1, w1, w3
    and w11, w0, #7
    and w12, w23, #8
    orr w12, w12, #7
Lphase_contact_column:
    lsr w2, w0, #3
    ldrh w2, [x5, x2]
    lsr w2, w2, w11
    tst w2, w12
    b.ne Lphase_contact_foot
    add w0, w0, w8
    cmp w0, w1
    b.le Lphase_contact_column
    b Lphase_contact_next
Lphase_contact_wide:
    mul w3, w3, w8
    sub w0, w0, w3
    sub w1, w1, w8
    sub w1, w1, w3
    add w1, w1, #1
    mov x11, #-1
    lsl x11, x11, x0
    and w0, w0, #-64
    sub w1, w1, w0
    add x5, x5, x0, lsr #3
    add x6, x5, x8, lsr #3
    add x7, x5, x8, lsr #2
    add x9, x6, x8, lsr #2
Lphase_contact_word:
    ldr x0, [x5], #8
    ldr x2, [x6], #8
    ldr x3, [x7], #8
    ldr x4, [x9], #8
    and x4, x4, x23
    orr x0, x0, x2
    orr x3, x3, x4
    orr x0, x0, x3
    and x0, x0, x11
    mov x11, #-1
    cmp w1, #64
    b.lo Lphase_contact_tail
    cbnz x0, Lphase_contact_foot
    sub w1, w1, #64
    b Lphase_contact_word
Lphase_contact_tail:
    mvn w1, w1
    lsl x0, x0, x1
    cbz x0, Lphase_contact_next
Lphase_contact_foot:
    mov w12, #13
    str w12, [x19, #12]
Lphase_contact_next:
    add x19, x19, #16
    cmp x19, x22
    b.lo Lphase_contact
    b phase_ribs
Lphase_ribs_recess:
    ldr w0, [x28, #TC.layer]
    cbz w0, Lphase_ribs_done
    add w12, w0, #1
    ldr w13, [x25, #nlayers]
    cmp w12, w13
    b.hs Lphase_ribs_done
    ldr w12, [x25, #height_um]
    cmp w12, #160
    b.lo Lphase_ribs_done
    ldr w12, [x25, #rib_clearance]
    cmp w12, #2
    b.hi Lphase_ribs_done
    ldr w23, [x25, #raster_stride]
    ldr x22, [x25, #raster_size]
    mul x0, x0, x22
    ldr x4, [x25, #model_grid]
    add x4, x4, x0
    sub x5, x4, x22
    add x6, x4, x22
    ldr x7, [x25, #support_grid]
    add x7, x7, x0
    area x21, UX
    add x21, x21, #4096
    mov x19, #0
    mov w20, #0
Lphase_ribs_recess_block:
    add x16, x6, x19
    ldp q6, q7, [x16]
    add x16, x4, x19
    ldp q28, q29, [x16]
    bic v6.16b, v6.16b, v28.16b
    bic v7.16b, v7.16b, v29.16b
    orr v28.16b, v6.16b, v7.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    cbz w12, Lphase_ribs_recess_empty
    add x11, x4, x19
    invoke box_2
    bic v6.16b, v6.16b, v20.16b
    bic v7.16b, v7.16b, v21.16b
    add x11, x5, x19
    invoke box_1
    and v6.16b, v6.16b, v20.16b
    and v7.16b, v7.16b, v21.16b
    add x11, x7, x19
    invoke box_2
    bic v6.16b, v6.16b, v20.16b
    bic v7.16b, v7.16b, v21.16b
    orr v28.16b, v6.16b, v7.16b
    umaxv b28, v28.16b
    umov w12, v28.b[0]
    orr w20, w20, w12
Lphase_ribs_recess_empty:
    add x16, x21, x19
    stp q6, q7, [x16]
    add x19, x19, #32
    cmp x19, x22
    b.lo Lphase_ribs_recess_block
    cbz w20, Lphase_ribs_done
    ldr w0, [x24, #cell_step]
    str w0, [x28, #TC.rib_pitch]
    ldr w0, [x25, #raster_rows]
    str w0, [x28, #TC.rows]
    str wzr, [x28, #TC.turned]
    mov w13, #14
    str w13, [x28, #TC.rib_kind]
    mov x22, x23
    invoke Lphase_ribs_rows
    mov w12, #1
    invoke cross_support
    b Lphase_ribs_rows
Lphase_ribs_rows:
    str wzr, [x28, #TC.rib_row]
    str wzr, [x28, #TC.light]
Lphase_ribs_row:
    ldr w0, [x28, #TC.rib_row]
    ldr w13, [x24, #cell_half]
    add w0, w0, w13
    mov w2, #0
    ldr w1, [x24, #cell_step]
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
    b.ne Lphase_ribs_ordinary
    ldr w12, [x28, #TC.layer]
    cbz w12, Lphase_ribs_scan
    sub x4, x9, x22
    ldr x1, [x4]
    sub x4, x4, x22
    ldr x12, [x4]
    orr x1, x1, x12
    ldr x12, [x9, x22]
    orr x1, x1, x12
    add x4, x9, x22, lsl #1
    ldr x12, [x4]
    orr x1, x1, x12
    bic x0, x0, x1
    b Lphase_ribs_scan
Lphase_ribs_ordinary:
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
    sub w0, w2, #1
    ldr w13, [x24, #cell_step]
    mul w0, w0, w13
    mov w13, #30000
    cmp w0, w13
    b.lo Lphase_ribs_done
    cmp w11, #14
    b.ne Lphase_ribs_classify
    ldr w12, [x28, #TC.layer]
    cbz w12, Lphase_ribs_valid
    mov w13, #0x0d40
    movk w13, #3, lsl #16
    cmp w0, w13
    b.lo Lphase_ribs_done
    ldr w13, [x28, #TC.turned]
    eor w12, w12, w13
    and w12, w12, #1
    orr w11, w11, w12, lsl #4
    b Lphase_ribs_valid
Lphase_ribs_classify:
    ldr w12, [x28, #TC.rib_kind]
    cmp w12, #9
    b.ne Lphase_ribs_valid
    mov w13, #0x86a0
    movk w13, #1, lsl #16
    cmp w0, w13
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
    ldr w13, [x24, #cell_half]
    add w0, w0, w13
    mov w2, #0
    ldr w1, [x24, #cell_step]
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
    ldr w14, [x24, #cell_step]
    mul w10, w10, w14
    mul w2, w2, w14
    ldr w13, [x25, #raster_y]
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
    ldr w14, [x24, #cell_step]
    mul w10, w10, w14
    mul w2, w2, w14
    ldr w13, [x25, #raster_x]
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
    mov x5, #PERSIST_LIMIT
    sub x5, x5, #16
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

.macro support_planes lane
    ldr d8, [x4, x9]
    ldr d9, [x4, x10]
    add x4, x4, x22
    and v8.8b, v8.8b, v9.8b
    and v8.8b, v8.8b, \lane\().8b
    ins \lane\().d[1], v8.d[0]
.endm

.macro support_tile op, a, b
    \op v16.4s, \a\().4s, \b\().4s
    and v16.16b, v16.16b, v22.16b
    fmov x0, d16
    cbz x0, 1f
    bl Lcross_support_tile
1:
    add x6, x6, x11, lsl #3
.endm

cross_support:
    str x30, [sp, #-16]!
    mov w13, #1
    str w13, [x28, #TC.turned]
    lsl w0, w22, #3
    str w0, [x28, #TC.rows]
    ldr w20, [x25, #raster_rows]
    add w11, w20, #63
    lsr w11, w11, #6
    lsl w11, w11, #3
    mul w23, w0, w11
    area x5, RAW_X
    lsl w1, w23, #1
    add w1, w1, #4096
    movi v31.2d, #0
Lcross_support_clear:
    stp q31, q31, [x5], #32
    stp q31, q31, [x5], #32
    subs x1, x1, #64
    b.ne Lcross_support_clear
    area x5, RAW_X+2048
    ldr x9, [x25, #raster_size]
    lsl x10, x9, #1
    movi v24.8h, #0xaa
    mov w0, #0xcccc
    dup v25.4s, w0
    mov w0, #0xf0f0f0f0
    dup v26.2d, x0
Lcross_support_row:
    mov x0, #-1
    lsl w1, w20, #3
    lsl x1, x0, x1
    cmp w20, #8
    csinv x0, x0, x1, hs
    dup v22.2d, x0
    mov x6, x5
    mov x19, #0
Lcross_support_word:
    add x4, x21, x19
    ld1 {v0.1d}, [x4], x22
    ld1 {v1.1d}, [x4], x22
    ld1 {v2.1d}, [x4], x22
    ld1 {v3.1d}, [x4], x22
    ld1 {v4.1d}, [x4], x22
    ld1 {v5.1d}, [x4], x22
    ld1 {v6.1d}, [x4], x22
    ldr d7, [x4]
    orr v8.8b, v0.8b, v1.8b
    orr v9.8b, v2.8b, v3.8b
    orr v10.8b, v4.8b, v5.8b
    orr v11.8b, v6.8b, v7.8b
    orr v8.8b, v8.8b, v9.8b
    orr v10.8b, v10.8b, v11.8b
    orr v8.8b, v8.8b, v10.8b
    fmov x0, d8
    cbz x0, Lcross_support_empty
    add x4, x21, x19
    cbnz w12, Lcross_support_zip
    support_planes v0
    support_planes v1
    support_planes v2
    support_planes v3
    support_planes v4
    support_planes v5
    support_planes v6
    support_planes v7
Lcross_support_zip:
    trn1 v8.16b, v0.16b, v1.16b
    trn2 v9.16b, v0.16b, v1.16b
    trn1 v10.16b, v2.16b, v3.16b
    trn2 v11.16b, v2.16b, v3.16b
    trn1 v12.16b, v4.16b, v5.16b
    trn2 v13.16b, v4.16b, v5.16b
    trn1 v14.16b, v6.16b, v7.16b
    trn2 v15.16b, v6.16b, v7.16b
    trn1 v0.8h, v8.8h, v10.8h
    trn2 v2.8h, v8.8h, v10.8h
    trn1 v1.8h, v9.8h, v11.8h
    trn2 v3.8h, v9.8h, v11.8h
    trn1 v4.8h, v12.8h, v14.8h
    trn2 v6.8h, v12.8h, v14.8h
    trn1 v5.8h, v13.8h, v15.8h
    trn2 v7.8h, v13.8h, v15.8h
    support_tile trn1, v0, v4
    support_tile trn1, v1, v5
    support_tile trn1, v2, v6
    support_tile trn1, v3, v7
    support_tile trn2, v0, v4
    support_tile trn2, v1, v5
    support_tile trn2, v2, v6
    support_tile trn2, v3, v7
    b Lcross_support_next
Lcross_support_empty:
    add x6, x6, x11, lsl #6
Lcross_support_next:
    add w19, w19, #8
    cmp w19, w22
    b.lo Lcross_support_word
    add x21, x21, x22, lsl #3
    add x5, x5, #1
    subs w20, w20, #8
    b.gt Lcross_support_row
    area x21, RAW_X+2048
    mov w22, w11
    ldr x30, [sp], #16
    ret
Lcross_support_tile:
    mov x16, x6
    add x17, x6, x23
    ushr v17.2d, v16.2d, #7
    eor v17.16b, v17.16b, v16.16b
    and v17.16b, v17.16b, v24.16b
    shl v18.2d, v17.2d, #7
    eor v16.16b, v16.16b, v17.16b
    eor v16.16b, v16.16b, v18.16b
    ushr v17.2d, v16.2d, #14
    eor v17.16b, v17.16b, v16.16b
    and v17.16b, v17.16b, v25.16b
    shl v18.2d, v17.2d, #14
    eor v16.16b, v16.16b, v17.16b
    eor v16.16b, v16.16b, v18.16b
    ushr v17.2d, v16.2d, #28
    eor v17.16b, v17.16b, v16.16b
    and v17.16b, v17.16b, v26.16b
    shl v18.2d, v17.2d, #28
    eor v16.16b, v16.16b, v17.16b
    eor v16.16b, v16.16b, v18.16b
    st1 {v16.b}[0], [x16], x11
    st1 {v16.b}[8], [x17], x11
    st1 {v16.b}[1], [x16], x11
    st1 {v16.b}[9], [x17], x11
    st1 {v16.b}[2], [x16], x11
    st1 {v16.b}[10], [x17], x11
    st1 {v16.b}[3], [x16], x11
    st1 {v16.b}[11], [x17], x11
    st1 {v16.b}[4], [x16], x11
    st1 {v16.b}[12], [x17], x11
    st1 {v16.b}[5], [x16], x11
    st1 {v16.b}[13], [x17], x11
    st1 {v16.b}[6], [x16], x11
    st1 {v16.b}[14], [x17], x11
    st1 {v16.b}[7], [x16], x11
    st1 {v16.b}[15], [x17], x11
    ret

ground_ribs:
    ldr x21, [x25, #layers]
    mov w20, #1
    ldr w22, [x25, #rib_reach]
    ldr w0, [x24, #cell_step]
    ldr w1, [x25, #support_margin]
    cmp w0, w1
    b.lo Lground_ribs_layer
    mov w0, #6
    mul w0, w22, w0
    mov w1, #5
    udiv w22, w0, w1
Lground_ribs_layer:
    ldr w13, [x25, #nlayers]
    cmp w20, w13
    b.hs Lground_ribs_done
    add x21, x21, #LAYER_size
    ldr x23, [x21, #LAYER.ribs]
    mov x19, x23
    ldr x13, [x21, #LAYER.limit]
    cmp x19, x13
    b.hs Lground_ribs_next
    area x15, LINE_FIRST
    area x14, RAW_X
    add x16, x25, #bed_limit
    ldp w0, w1, [x16]
    cmp w0, w1
    csel w0, w0, w1, hi
    add w0, w0, w22
    lsr w0, w0, #20
    mov x1, x15
    movi v0.2d, #0
Lground_ribs_clear:
    stp q0, q0, [x1], #32
    stp q0, q0, [x1], #32
    subs w0, w0, #1
    b.hs Lground_ribs_clear
    ldur x4, [x21, #(LAYER.ribs - LAYER_size)]
    ldur x5, [x21, #(LAYER.limit - LAYER_size)]
    mov w2, #1
Lground_ribs_index:
    cmp x4, x5
    b.hs Lground_ribs_rib
    ldp w0, w1, [x4, #8]
    cmp w1, #14
    b.hs Lground_ribs_unindexed
    lsr w0, w0, #16
    ldr w1, [x15, x0, lsl #2]
    str w2, [x15, x0, lsl #2]
    str w1, [x14, x2, lsl #2]
Lground_ribs_unindexed:
    add x4, x4, #16
    add w2, w2, #1
    b Lground_ribs_index
Lground_ribs_rib:
    ldr x13, [x21, #LAYER.limit]
    cmp x19, x13
    b.hs Lground_ribs_next
    ldr w12, [x19, #12]
    cmp w12, #13
    b.hs Lground_ribs_keep
    ldr w8, [x19]
    ldr w9, [x19, #4]
    ldr w10, [x19, #8]
    sub w8, w8, w22
    add w9, w9, w22
    cmp w8, #0
    csel w11, wzr, w8, lt
    lsr w11, w11, #16
    lsr w12, w9, #16
    ldur x5, [x21, #(LAYER.ribs - LAYER_size)]
    sub x5, x5, #16
    sub w6, w10, w22
    add w7, w10, w22
Lground_ribs_bucket:
    ldr w2, [x15, x11, lsl #2]
    cbz w2, Lground_ribs_more
Lground_ribs_scan:
    add x4, x5, x2, lsl #4
    ldr w0, [x4, #8]
    cmp w0, w8
    ccmp w0, w9, #0, ge
    b.gt Lground_ribs_skip
    ldp w0, w1, [x4]
    cmp w0, w7
    ccmp w6, w1, #0, le
    b.gt Lground_ribs_skip
    ldr w13, [x25, #rib_reach]
    cmp w22, w13
    b.eq Lground_ribs_keep
    subs w0, w0, w10
    b.gt Lground_ribs_corner
    subs w0, w10, w1
    b.le Lground_ribs_keep
Lground_ribs_corner:
    ldr w1, [x4, #8]
    ldp w3, w13, [x19]
    subs w3, w1, w3
    b.lt Lground_ribs_distance
    subs w3, w1, w13
    b.le Lground_ribs_keep
Lground_ribs_distance:
    smull x0, w0, w0
    smaddl x0, w3, w3, x0
    umull x1, w22, w22
    cmp x0, x1
    b.ls Lground_ribs_keep
Lground_ribs_skip:
    ldr w2, [x14, x2, lsl #2]
    cbnz w2, Lground_ribs_scan
Lground_ribs_more:
    add w11, w11, #1
    cmp w11, w12
    b.ls Lground_ribs_bucket
Lground_ribs_model:
    mov w0, w20
    ldr w13, [x25, #gap_steps]
    sub w0, w0, w13
    subs w0, w0, #1
    b.mi Lground_ribs_drop
    invoke Lground_ribs_project
    ldr w8, [x25, #raster_stride]
    sub w0, w0, #1
    sub w1, w1, #1
Lground_ribs_point:
    lsr w2, w0, #3
    add x2, x5, x2
    ldrh w9, [x2]
    ldrh w10, [x2, x8]
    sub x2, x2, x8
    orr w9, w9, w10
    ldrh w10, [x2]
    orr w9, w9, w10
    and w2, w0, #7
    lsr w9, w9, w2
    tst w9, #7
    b.ne Lground_ribs_keep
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
    mov w14, #LAYER_size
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
    tbz w1, #4, Lsupport_paths_append
    mov x12, x21
    mov x21, x22
    mov x22, x12
Lsupport_paths_append:
    movz w13, #0x7, lsl #16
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
    cmp w1, #14
    b.lo Lsupport_paths_link
    ldr w12, [x28, #TC.layer]
    cbnz w12, Lsupport_paths_flush
Lsupport_paths_link:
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
    ldr w13, [x24, #cell_half]
    sub w2, w2, w13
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
    tbz w1, #4, Lsupport_paths_store
    and w1, w1, #15
    mov x12, x21
    mov x21, x22
    mov x22, x12
Lsupport_paths_store:
    sub w2, w2, w4
    ldr d29, [x25, #width_inner]
    fcvt s0, d29
    invoke add_path
    b Lsupport_paths_rib
Lsupport_paths_done:
    ret
