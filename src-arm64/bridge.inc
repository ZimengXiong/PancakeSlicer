bridge_axis:
    ldr w0, [x28, #TC.layer]
    mov w2, w0
    mov w13, #1
    and w2, w2, w13
    str w2, [x28, #TC.direction]
    mov w13, #1
    str w13, [x28, #TC.grounded]
    cmp w0, #0
    b.eq Lbridge_axis_done
    ldr w23, [x25, #raster_stride]
    add x16, x25, #raster_size
    ldr x1, [x16]
    mul x0, x0, x1
    add x16, x25, #need_grid
    ldr x13, [x16]
    add x0, x0, x13
    add x16, x28, #TC.map
    str x0, [x16]
    mov x5, x0
    sub x5, x5, x23
    mov w19, #0
    mov w20, #0
    mov w8, #0
    mov w9, #0
    mov w10, #0
    mov w22, #0
Lbridge_axis_score:
    ldr x2, [x0]
    cmp x2, #0
    b.eq Lbridge_axis_next
    fmov d31, x2
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w4, v31.b[0]
    add w10, w10, w4
    add x16, x0, x23, lsl #1
    ldr x11, [x16]
    ldr x13, [x5]
    and x11, x11, x13
    ldr x13, [x0, x23]
    and x11, x11, x13
    ldr x13, [x5]
    and x11, x11, x13
    and x11, x11, x2
    mov x21, x11
    lsr x21, x21, #1
    and x11, x11, x21
    mov x21, x11
    lsr x21, x21, #2
    and x11, x11, x21
    fmov d31, x11
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w11, v31.b[0]
    add w22, w22, w11
    ldr x4, [x0, #-8]
    mov x11, x2
    extr x11, x11, x4, #63
    bic x11, x2, x11
    fmov d31, x11
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w11, v31.b[0]
    add w19, w19, w11
    ldr x4, [x5]
    bic x11, x2, x4
    fmov d31, x11
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w11, v31.b[0]
    add w20, w20, w11
    ldr x11, [x5, #-8]
    mov x21, x4
    extr x21, x21, x11, #63
    bic x21, x2, x21
    fmov d31, x21
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w21, v31.b[0]
    add w8, w8, w21
    ldr x11, [x5, #8]
    extr x4, x11, x4, #1
    bic x4, x2, x4
    fmov d31, x4
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w4, v31.b[0]
    add w9, w9, w4
Lbridge_axis_next:
    add x0, x0, #8
    add x5, x5, #8
    subs x1, x1, #8
    b.ne Lbridge_axis_score
    cmp w10, #0
    b.eq Lbridge_axis_done
    str wzr, [x28, #TC.grounded]
    cmp w22, #12
    b.lo Lbridge_axis_done
    mov w0, #0
    cmp w9, w8
    cset w0, hi
    csel w8, w9, w8, hi
    mov w14, #100
    mul w8, w8, w14
    mov w14, #141
    mul w19, w19, w14
    mov w14, #141
    mul w20, w20, w14
    mov w2, #2
    cmp w19, w8
    csel w0, w2, w0, hi
    csel w8, w19, w8, hi
    add w2, w2, #1
    cmp w20, w8
    csel w0, w2, w0, hi
    str w0, [x28, #TC.direction]
Lbridge_axis_done:
    ret

mark_overhangs:
    ldr w12, [x28, #TC.grounded]
    cmp w12, #0
    b.ne Lmark_overhangs_done
    area x8, PV_X
    area x9, PV_Y
    add x16, x24, #cell_inv
    ld1r {v12.2d}, [x16]
    add x16, x25, #raster_x
    ldr d14, [x16]
    add x16, x28, #TC.map
    ldr x5, [x16]
    ldr w23, [x25, #raster_stride]
    lsl w21, w23, #3
    mov w19, #0
Lmark_overhangs_path:
    ldr w13, [x28, #TC.npath]
    cmp w19, w13
    b.hs Lmark_overhangs_done
    add x16, x28, x19, lsl #2
    movz x17, #0xde00, lsl #0
    movk x17, #0x1e2e, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    add w19, w19, #1
    cmp w0, #1
    b.ls Lmark_overhangs_wall
    cmp w0, #3
    b.lo Lmark_overhangs_path
    cmp w0, #5
    b.hi Lmark_overhangs_path
    mov w10, #7
    mov w11, #6
    b Lmark_overhangs_walk
Lmark_overhangs_wall:
    mov w10, #8
    mov w11, #2
Lmark_overhangs_walk:
    add x16, x28, x19, lsl #2
    movz x17, #0xbb7c, lsl #0
    movk x17, #0x1e0e, lsl #16
    add x16, x16, x17
    ldr w4, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0xccbc, lsl #0
    movk x17, #0x1e1e, lsl #16
    add x16, x16, x17
    ldr w20, [x16]
    add w20, w20, w4
    ldr s0, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    fmul v0.2d, v0.2d, v12.2d
Lmark_overhangs_edge:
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
Lmark_overhangs_point:
    fcvtns v29.2d, v0.2d
    xtn v6.2s, v29.2d
    sub v6.4s, v6.4s, v14.4s
    fmov w0, s6
    umov w2, v6.s[1]
    cmp w0, w21
    b.hs Lmark_overhangs_skip
    ldr w13, [x25, #raster_rows]
    cmp w2, w13
    b.hs Lmark_overhangs_skip
    mul w2, w2, w23
    add x16, x5, x2
    asr w13, w0, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    and w12, w12, w14
    cmp w12, #1
    cmp wzr, w12
    b.hs Lmark_overhangs_skip
    subs w11, w11, #1
    b.eq Lmark_overhangs_found
Lmark_overhangs_skip:
    fadd v0.2d, v0.2d, v4.2d
    subs w1, w1, #1
    b.ne Lmark_overhangs_point
    mov v0.16b, v2.16b
    add w0, w4, #1
    cmp w0, w20
    b.lo Lmark_overhangs_edge
    b Lmark_overhangs_path
Lmark_overhangs_found:
    add x16, x28, x19, lsl #2
    movz x17, #0xddfc, lsl #0
    movk x17, #0x1e2e, lsl #16
    add x16, x16, x17
    str w10, [x16]
    b Lmark_overhangs_path
Lmark_overhangs_done:
    ret
