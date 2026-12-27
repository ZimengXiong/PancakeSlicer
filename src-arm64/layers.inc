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

reserve:
    add w1, w1, #63
    and w1, w1, #-64
    ldr w12, [x25, #pipelined]
    cbz w12, Lreserve_private
    ldr x13, [x28, #TC.home]
    add x16, x13, #LAYER.used
    ldadd w1, w0, [x16]
    add w2, w0, w1
    cmp w2, #(1 << (SLAB_SHIFT - 12)), lsl #12
    b.hi Lreserve_apart
    ldr x5, [x13, #LAYER.store]
    add x5, x5, x0
    ret
Lreserve_apart:
    mov w4, w1
    invoke map_pages
    mov x5, x0
    ret
Lreserve_private:
    ldr x5, [x28, #TC.persist]
    add x0, x5, x1
    str x0, [x28, #TC.persist]
    sub x0, x0, x28
    mov x1, #PERSIST_LIMIT
    cmp x0, x1
    b.hi too_complex
    ret

.macro keep_array field, layer, from, count, set
    ldr w1, [\set, #\count]
    lsl w1, w1, #2
    add w1, w1, #127
    and w1, w1, #-64
    invoke reserve
    str x5, [\layer, #\field]
    ldr x4, [\set, #\from]
    ldr w1, [\set, #\count]
    lsl w1, w1, #2
1:
    ldp q0, q1, [x4], #32
    ldp q2, q3, [x4], #32
    stp q0, q1, [x5], #32
    stp q2, q3, [x5], #32
    subs w1, w1, #64
    b.gt 1b
.endm

contour_layer:
    invoke chain_layer
    mov w13, #1
    str w13, [x28, #TC.normalizing]
    ldr x0, [x24, #base_eps]
    str x0, [x28, #TC.eps]
    ldr x0, [x24, #base_eps2]
    str x0, [x28, #TC.eps2]
    ldr x0, [x24, #base_area]
    str x0, [x28, #TC.min_area]
    add x4, x28, #TC.setA
    invoke simplify
    mov w13, #0x1ff00
    cmp w1, w13
    b.hi too_complex
    str w0, [x28, #TC.setA + SET.nc]
    str w1, [x28, #TC.setA + SET.ns]
    str xzr, [x28, #TC.grow]
    add x19, x28, #TC.setA
    ldr w12, [x19, #SET.nc]
    cbz w12, Lcontour_layer_keep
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
    cbz w0, Lcontour_layer_keep
    add x19, x28, #TC.setE
    ldr w12, [x28, #TC.normalizing]
    cmp w12, #3
    b.eq Lcontour_layer_keep
    ldr w12, [x28, #TC.nev]
    cmp w12, #1
    b.eq Lcontour_layer_keep
    add x4, x28, #TC.setA
    mov x5, x19
    ldr d0, [x24, #base_grow]
    str d0, [x28, #TC.grow]
    ldr q29, [x24, #sign_both]
    eor v0.16b, v0.16b, v29.16b
    invoke offset
    add x19, x28, #TC.setE
Lcontour_layer_keep:
    str wzr, [x28, #TC.normalizing]
    ldr w21, [x28, #TC.layer]
    mov w14, #LAYER_size
    mul w21, w21, w14
    ldr x13, [x25, #layers]
    add x21, x21, x13
    ldr x0, [x28, #TC.grow]
    str x0, [x21, #LAYER.grow]
    ldr w0, [x19, #SET.nc]
    str w0, [x21, #LAYER.nc]
    ldr w0, [x19, #SET.ns]
    str w0, [x21, #LAYER.ns]
    keep_array LAYER.x, x21, SET.x, SET.ns, x19
    keep_array LAYER.y, x21, SET.y, SET.ns, x19
    keep_array LAYER.cs, x21, SET.cs, SET.nc, x19
    keep_array LAYER.cn, x21, SET.cn, SET.nc, x19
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
    invoke outer_layer
    b rasterize
outer_layer:
    str wzr, [x28, #TC.npath]
    str wzr, [x28, #TC.npoint]
    ldr w0, [x28, #TC.layer]
    mov w14, #LAYER_size
    mul w0, w0, w14
    ldr x13, [x25, #layers]
    add x0, x0, x13
    str x0, [sp, #-16]!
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
    str x1, [x28, #TC.grow]
    ldr d0, [x28, #TC.grow]
    ldr d29, [x24, #two]
    fmul d2, d0, d29
    str d2, [x28, #TC.md_deduct]
    ldr d2, [x25, #step_first]
    ldr d29, [x24, #units]
    fmul d2, d2, d29
    fadd d0, d0, d2
    str d0, [x28, #TC.save + 128]
    ldr d29, [x24, #half]
    fmul d2, d2, d29
    ldr d29, [x24, #margin_wall]
    fmax d2, d2, d29
    str d2, [x28, #TC.save + 136]
    ldr x0, [x24, #thin_least]
    str x0, [x28, #TC.md_min]
    str wzr, [x28, #TC.med_role]
    add x21, x28, #TC.setN0
    invoke shrink
    ldr x20, [sp], #16
    ldr w0, [x21, #SET.nc]
    str w0, [x20, #LAYER.onc]
    ldr w1, [x21, #SET.ns]
    str w1, [x20, #LAYER.ons]
    cbz w0, Louter_persist_med
    keep_array LAYER.ox, x20, SET.x, SET.ns, x21
    keep_array LAYER.oy, x20, SET.y, SET.ns, x21
    keep_array LAYER.ocs, x20, SET.cs, SET.nc, x21
    keep_array LAYER.ocn, x20, SET.cn, SET.nc, x21
Louter_persist_med:
    ldr w8, [x28, #TC.npath]
    ldr w9, [x28, #TC.npoint]
    str w8, [x20, #LAYER.mnpath]
    str w9, [x20, #LAYER.mnpoint]
    cbz w8, Louter_persist_done
    add w1, w9, w9, lsl #1
    add w1, w1, w8, lsl #2
    lsl w1, w1, #2
    invoke reserve
    str x5, [x20, #LAYER.mptr]
    ldr w8, [x28, #TC.npath]
    ldr w9, [x28, #TC.npoint]
    lsl x10, x8, #2
    lsl x11, x9, #2
    address x4, x28, PA_S
    mov x1, x10
    invoke copy_bytes
    address x4, x28, PA_C
    mov x1, x10
    invoke copy_bytes
    address x4, x28, PA_R
    mov x1, x10
    invoke copy_bytes
    address x4, x28, PA_W
    mov x1, x10
    invoke copy_bytes
    area x4, PV_X
    mov x1, x11
    invoke copy_bytes
    area x4, PV_Y
    mov x1, x11
    invoke copy_bytes
    area x4, PV_W
    mov x1, x11
    invoke copy_bytes
Louter_persist_done:
    mov x4, x21
    mov w1, #0
    str x21, [sp, #-16]!
    invoke add_loops
    ldr x21, [sp], #16
    ret

restore_outer:
    ldr w0, [x28, #TC.layer]
    mov w14, #LAYER_size
    mul w0, w0, w14
    ldr x13, [x25, #layers]
    add x20, x0, x13
    add x21, x28, #TC.setB
    ldr x1, [x20, #LAYER.ox]
    str x1, [x21]
    ldr x1, [x20, #LAYER.oy]
    str x1, [x21, #SET.y]
    ldr x1, [x20, #LAYER.ocs]
    str x1, [x21, #SET.cs]
    ldr x1, [x20, #LAYER.ocn]
    str x1, [x21, #SET.cn]
    ldr w1, [x20, #LAYER.onc]
    str w1, [x21, #SET.nc]
    ldr w1, [x20, #LAYER.ons]
    str w1, [x21, #SET.ns]
    ldr w8, [x20, #LAYER.mnpath]
    ldr w9, [x20, #LAYER.mnpoint]
    str w8, [x28, #TC.npath]
    str w9, [x28, #TC.npoint]
    cbz w8, Lrestore_loops
    area x0, PA_SPLIT
    mov w1, w8
1:
    str xzr, [x0], #8
    subs w1, w1, #8
    b.gt 1b
    ldr x4, [x20, #LAYER.mptr]
    lsl x10, x8, #2
    lsl x11, x9, #2
    address x5, x28, PA_S
    mov x1, x10
    invoke copy_bytes
    address x5, x28, PA_C
    mov x1, x10
    invoke copy_bytes
    address x5, x28, PA_R
    mov x1, x10
    invoke copy_bytes
    address x5, x28, PA_W
    mov x1, x10
    invoke copy_bytes
    area x5, PV_X
    mov x1, x11
    invoke copy_bytes
    area x5, PV_Y
    mov x1, x11
    invoke copy_bytes
    area x5, PV_W
    mov x1, x11
    invoke copy_bytes
Lrestore_loops:
    mov x4, x21
    mov w1, #0
    str x21, [sp, #-16]!
    invoke add_loops
    ldr x21, [sp], #16
    ret

inner_walls:
    ldr x0, [x24, #gap_least]
    str x0, [x28, #TC.md_min]
    mov w13, #2
    str w13, [x28, #TC.med_role]
    ldr d4, [x25, #space_outer]
    ldr d2, [x25, #step_second]
    ldr w12, [x28, #TC.layer]
    cbnz w12, Linner_walls_regular
    ldr d29, [x25, #first_spacing]
    fadd d4, d4, d29
    ldr d29, [x25, #first_spacing]
    fadd d2, d2, d29
Linner_walls_regular:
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
    str d2, [x28, #TC.save + 128]
    ldr d29, [x24, #units]
    fmul d4, d4, d29
    str d4, [x28, #TC.md_deduct]
    ldr x0, [x24, #margin_wall]
    str x0, [x28, #TC.save + 136]
    mov x19, x21
    str x19, [x28, #TC.parent]
    invoke other_set
    invoke shrink
    invoke reject_collapsed
    mov x4, x21
    mov w1, #1
    str x21, [sp, #-16]!
    invoke add_loops
    ldr x21, [sp], #16
    ldr d2, [x25, #space_inner]
    ldr w12, [x28, #TC.layer]
    cbnz w12, Linner_walls_inner
    ldr d29, [x25, #first_spacing]
    fadd d2, d2, d29
Linner_walls_inner:
    mov v4.16b, v2.16b
    b Linner_walls_wall
Linner_walls_done:
    ret

path_layer:
    invoke restore_outer
    invoke inner_walls
    ldr w12, [x25, #shell_only]
    cbz w12, Lpath_layer_core
    invoke bridge_axis
    b Lpath_layer_finish
Lpath_layer_core:
    ldr d29, [x24, #units]
    fmul d4, d4, d29
    str d4, [x28, #TC.md_deduct]
    ldr d2, [x25, #step_fill]
    ldr w12, [x28, #TC.layer]
    cbnz w12, Lpath_layer_regular
    ldr d0, [x25, #first_spacing]
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    fadd d2, d2, d0
Lpath_layer_regular:
    ldr d29, [x24, #units]
    fmul d2, d2, d29
    str d2, [x28, #TC.save + 128]
    ldr x0, [x24, #margin_fill]
    str x0, [x28, #TC.save + 136]
    mov x19, x21
    invoke other_set
    invoke shrink
    str x21, [x28, #TC.core]
    invoke bridge_axis
    ldr x4, [x28, #TC.core]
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
    cbz w12, Lshrink_done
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
    ldr d0, [x28, #TC.save + 128]
    ldr d29, [x28, #TC.save + 136]
    fadd d0, d0, d29
    fadd d2, d0, d0
    str d2, [x28, #TC.md_max]
    str x21, [sp, #-16]!
    invoke offset
    invoke medial
    ldr x21, [sp], #16
    ldr w12, [x28, #TC.setE + SET.nc]
    cbz w12, Lshrink_done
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
    ldr d0, [x28, #TC.save + 136]
    ldr q29, [x24, #sign_both]
    eor v0.16b, v0.16b, v29.16b
    str x21, [sp, #-16]!
    invoke offset
    ldr x21, [sp], #16
Lshrink_done:
    ret
