phase_contours:
    mov w0, #1
    add x16, x25, #next_contour
    ldaddal w0, w0, [x16]
    ldr w13, [x25, #nlayers]
    cmp w0, w13
    b.hs Lphase_contours_done
    str w0, [x28, #TC.layer]
    invoke contour_layer
    b phase_contours
Lphase_contours_done:
    ret

contour_layer:
    invoke chain_layer
    ldr x0, [x24, #base_eps]
    str x0, [x28, #TC.eps]
    ldr x0, [x24, #base_eps2]
    str x0, [x28, #TC.eps2]
    ldr x0, [x24, #base_area]
    str x0, [x28, #TC.min_area]
    add x4, x28, #TC.setA
    invoke simplify
    str w0, [x28, #TC.setA + SET.nc]
    str w1, [x28, #TC.setA + SET.ns]
    add x16, x28, #TC.grow
    str xzr, [x16]
    add x19, x28, #TC.setA
    ldr w12, [x19, #SET.nc]
    cmp w12, #0
    b.eq Lcontour_layer_keep
    mov x4, x19
    add x5, x28, #TC.setE
    str wzr, [x28, #TC.track]
    mov w13, #1
    str w13, [x28, #TC.lazy]
    movi v0.2d, #0
    movi v1.2d, #0
    invoke offset
    str wzr, [x28, #TC.lazy]
    add x19, x28, #TC.setA
    ldr w0, [x28, #TC.nev]
    sub w0, w0, #1
    ldr w13, [x28, #TC.dropped]
    orr w0, w0, w13
    cmp w0, #0
    b.eq Lcontour_layer_keep
    add x19, x28, #TC.setE
    ldr w12, [x28, #TC.nev]
    cmp w12, #1
    b.eq Lcontour_layer_keep
    add x4, x28, #TC.setA
    mov x5, x19
    ldr d0, [x24, #base_grow]
    add x16, x28, #TC.grow
    str d0, [x16]
    ldr q29, [x24, #sign_both]
    eor v0.16b, v0.16b, v29.16b
    invoke offset
    add x19, x28, #TC.setE
Lcontour_layer_keep:
    ldr w21, [x28, #TC.layer]
    mov w14, #120
    mul w21, w21, w14
    ldr x13, [x25, #layers]
    add x21, x21, x13
    add x16, x28, #TC.grow
    ldr x0, [x16]
    str x0, [x21, #LAYER.grow]
    ldr w0, [x19, #SET.nc]
    str w0, [x21, #LAYER.nc]
    ldr w0, [x19, #SET.ns]
    str w0, [x21, #LAYER.ns]
    ldr x5, [x28, #TC.persist]
    str x5, [x21]
    ldr x4, [x19]
    ldr w1, [x19, #SET.ns]
    lsl w1, w1, #2
    add w1, w1, #63
    lsr w1, w1, #6
    add x1, x1, #1
Lloc294_copy:
    ldp q0, q1, [x4]
    add x16, x4, #32
    ldp q2, q3, [x16]
    stp q0, q1, [x5]
    add x16, x5, #32
    stp q2, q3, [x16]
    add x4, x4, #64
    add x5, x5, #64
    subs w1, w1, #1
    b.ne Lloc294_copy
    str x5, [x21, #LAYER.y]
    ldr x4, [x19, #SET.y]
    ldr w1, [x19, #SET.ns]
    lsl w1, w1, #2
    add w1, w1, #63
    lsr w1, w1, #6
    add x1, x1, #1
Lloc295_copy:
    ldp q0, q1, [x4]
    add x16, x4, #32
    ldp q2, q3, [x16]
    stp q0, q1, [x5]
    add x16, x5, #32
    stp q2, q3, [x16]
    add x4, x4, #64
    add x5, x5, #64
    subs w1, w1, #1
    b.ne Lloc295_copy
    str x5, [x21, #LAYER.cs]
    ldr x4, [x19, #SET.cs]
    ldr w1, [x19, #SET.nc]
    lsl w1, w1, #2
    add w1, w1, #63
    lsr w1, w1, #6
    add x1, x1, #1
Lloc296_copy:
    ldp q0, q1, [x4]
    add x16, x4, #32
    ldp q2, q3, [x16]
    stp q0, q1, [x5]
    add x16, x5, #32
    stp q2, q3, [x16]
    add x4, x4, #64
    add x5, x5, #64
    subs w1, w1, #1
    b.ne Lloc296_copy
    str x5, [x21, #LAYER.cn]
    ldr x4, [x19, #SET.cn]
    ldr w1, [x19, #SET.nc]
    lsl w1, w1, #2
    add w1, w1, #63
    lsr w1, w1, #6
    add x1, x1, #1
Lloc297_copy:
    ldp q0, q1, [x4]
    add x16, x4, #32
    ldp q2, q3, [x16]
    stp q0, q1, [x5]
    add x16, x5, #32
    stp q2, q3, [x16]
    add x4, x4, #64
    add x5, x5, #64
    subs w1, w1, #1
    b.ne Lloc297_copy
    str x5, [x28, #TC.persist]
    mov x4, x19
    str x19, [sp, #-16]!
    str x21, [sp, #-16]!
    mov w0, #0
    invoke hatch
    invoke persist_hatch
    ldr x21, [sp], #16
    ldr x19, [sp], #16
    str x0, [x21, #LAYER.h0]
    str x21, [sp, #-16]!
    mov x4, x19
    mov w0, #1
    invoke hatch
    invoke persist_hatch
    ldr x21, [sp], #16
    str x0, [x21, #LAYER.h1]
    str x21, [sp, #-16]!
    mov x4, x21
    mov w0, #2
    invoke hatch
    invoke persist_hatch
    ldr x21, [sp], #16
    str x0, [x21, #LAYER.h0 + 2 * 8]
    str x21, [sp, #-16]!
    mov x4, x21
    mov w0, #3
    invoke hatch
    invoke persist_hatch
    ldr x21, [sp], #16
    str x0, [x21, #LAYER.h0 + 3 * 8]
    ldr w12, [x25, #pattern]
    cmp w12, #2
    b.ne Lcontour_layer_prepared
    mov w13, #2
    str w13, [x28, #TC.pass]
    str x21, [sp, #-16]!
    mov x4, x21
    mov w0, #2
    invoke hatch
    invoke persist_hatch
    ldr x21, [sp], #16
    str x0, [x21, #72]
    str x21, [sp, #-16]!
    mov x4, x21
    mov w0, #3
    invoke hatch
    invoke persist_hatch
    ldr x21, [sp], #16
    str x0, [x21, #80]
    str wzr, [x28, #TC.pass]
Lcontour_layer_prepared:
    ldr x0, [x28, #TC.persist]
    sub x0, x0, x28
    movz x1, #0x1ea0, lsl #16
    movk x1, #0x1, lsl #32
    cmp x0, x1
    b.hi too_complex
    invoke outer_layer
    b rasterize

outer_layer:
    str wzr, [x28, #TC.npath]
    str wzr, [x28, #TC.npoint]
    ldr w0, [x28, #TC.layer]
    mov w14, #120
    mul w0, w0, w14
    ldr x13, [x25, #layers]
    add x0, x0, x13
    add x19, x28, #TC.setB
    ldr x1, [x0]
    str x1, [x19]
    ldr x1, [x0, #LAYER.y]
    str x1, [x19, #SET.y]
    ldr x1, [x0, #LAYER.cs]
    str x1, [x19, #SET.cs]
    ldr x1, [x0, #LAYER.cn]
    str x1, [x19, #SET.cn]
    ldr w1, [x0, #LAYER.nc]
    str w1, [x19, #SET.nc]
    ldr w1, [x0, #LAYER.ns]
    str w1, [x19, #SET.ns]
    ldr x1, [x0, #LAYER.grow]
    add x16, x28, #TC.grow
    str x1, [x16]
    add x16, x28, #TC.grow
    ldr d0, [x16]
    ldr d29, [x24, #two]
    fmul d2, d0, d29
    add x16, x28, #TC.md_deduct
    str d2, [x16]
    ldr d2, [x25, #step_first]
    ldr d29, [x24, #units]
    fmul d2, d2, d29
    fadd d0, d0, d2
    add x16, x28, #TC.save + 128
    str d0, [x16]
    ldr x0, [x24, #margin_wall]
    add x16, x28, #TC.save + 136
    str x0, [x16]
    ldr x0, [x24, #thin_least]
    add x16, x28, #TC.md_min
    str x0, [x16]
    str wzr, [x28, #TC.med_role]
    add x21, x28, #TC.setN0
    invoke shrink
    mov x4, x21
    mov w1, #0
    str x21, [sp, #-16]!
    invoke add_loops
    ldr x21, [sp], #16
    ret

inner_walls:
    ldr x0, [x24, #gap_least]
    add x16, x28, #TC.md_min
    str x0, [x16]
    mov w13, #2
    str w13, [x28, #TC.med_role]
    ldr d4, [x25, #space_outer]
    ldr d2, [x25, #step_second]
    mov w13, #1
    str w13, [x28, #TC.save + 144]
Linner_walls_wall:
    ldr w0, [x28, #TC.save + 144]
    ldr w13, [x25, #opt_walls]
    cmp w0, w13
    b.hs Linner_walls_done
    ldr w12, [x28, #TC.save + 144]
    add w12, w12, #1
    str w12, [x28, #TC.save + 144]
    ldr d29, [x24, #units]
    fmul d2, d2, d29
    add x16, x28, #TC.save + 128
    str d2, [x16]
    ldr d29, [x24, #units]
    fmul d4, d4, d29
    add x16, x28, #TC.md_deduct
    str d4, [x16]
    ldr x0, [x24, #margin_wall]
    add x16, x28, #TC.save + 136
    str x0, [x16]
    mov x19, x21
    invoke other_set
    invoke shrink
    mov x4, x21
    mov w1, #1
    str x21, [sp, #-16]!
    invoke add_loops
    ldr x21, [sp], #16
    ldr d2, [x25, #space_inner]
    mov v4.16b, v2.16b
    b Linner_walls_wall
Linner_walls_done:
    ret

path_layer:
    invoke outer_layer
    invoke inner_walls
    ldr w12, [x25, #shell_only]
    cmp w12, #0
    b.eq Lpath_layer_core
    invoke bridge_axis
    b Lpath_layer_finish
Lpath_layer_core:
    ldr d29, [x24, #units]
    fmul d4, d4, d29
    add x16, x28, #TC.md_deduct
    str d4, [x16]
    ldr d2, [x25, #step_fill]
    ldr d29, [x24, #units]
    fmul d2, d2, d29
    add x16, x28, #TC.save + 128
    str d2, [x16]
    ldr x0, [x24, #margin_fill]
    add x16, x28, #TC.save + 136
    str x0, [x16]
    mov x19, x21
    invoke other_set
    invoke shrink
    add x16, x28, #TC.core
    str x21, [x16]
    invoke bridge_axis
    add x16, x28, #TC.core
    ldr x4, [x16]
    invoke fill
Lpath_layer_finish:
    invoke mark_overhangs
    invoke adhesion
    b support_paths

other_set:
    add x0, x28, #TC.setN0
    add x1, x28, #TC.setN1
    cmp x21, x0
    mov x21, x0
    csel x21, x1, x21, eq
    ret

shrink:
    str wzr, [x21, #SET.nc]
    mov w13, #16
    str w13, [x21, #SET.ns]
    ldr w12, [x19, #SET.nc]
    cmp w12, #0
    b.eq Lshrink_done
    mov w13, #1
    str w13, [x28, #TC.track]
    mov w13, #1
    str w13, [x28, #TC.lazy]
    ldr x0, [x24, #core_eps]
    str x0, [x28, #TC.eps]
    ldr x0, [x24, #core_eps2]
    str x0, [x28, #TC.eps2]
    ldr x0, [x24, #core_area]
    str x0, [x28, #TC.min_area]
    mov x4, x19
    add x5, x28, #TC.setE
    add x16, x28, #TC.save + 128
    ldr d0, [x16]
    add x16, x28, #TC.save + 136
    ldr d29, [x16]
    fadd d0, d0, d29
    fadd d2, d0, d0
    add x16, x28, #TC.md_max
    str d2, [x16]
    str x21, [sp, #-16]!
    invoke offset
    invoke medial
    ldr x21, [sp], #16
    ldr w12, [x28, #TC.setE + SET.nc]
    cmp w12, #0
    b.eq Lshrink_done
    str wzr, [x28, #TC.track]
    str wzr, [x28, #TC.lazy]
    ldr x0, [x24, #wall_eps]
    str x0, [x28, #TC.eps]
    ldr x0, [x24, #wall_eps2]
    str x0, [x28, #TC.eps2]
    ldr x0, [x24, #wall_area]
    str x0, [x28, #TC.min_area]
    add x4, x28, #TC.setE
    mov x5, x21
    add x16, x28, #TC.save + 136
    ldr d0, [x16]
    ldr q29, [x24, #sign_both]
    eor v0.16b, v0.16b, v29.16b
    str x21, [sp, #-16]!
    invoke offset
    ldr x21, [sp], #16
Lshrink_done:
    ret
