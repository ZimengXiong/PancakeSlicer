adhesion:
    ldr w12, [x28, #TC.layer]
    cbnz w12, Ladhesion_done
    ldr w0, [x25, #skirt_count]
    ldr w13, [x25, #brim_count]
    add w0, w0, w13
    str w0, [x28, #TC.brims]
    cbz w0, Ladhesion_done
    area x5, UMC
    movz w1, #0x800, lsl #0
    movk w1, #0x4, lsl #16
    mov w0, #0
1:
    str x0, [x5], #8
    subs x1, x1, #1
    b.ne 1b
    str wzr, [x28, #TC.save + 160]
    str wzr, [x28, #TC.save + 164]
    ldr x4, [x25, #layers]
    add x5, x28, #TC.setN0
Ladhesion_loop:
    ldr w12, [x4, #SET.nc]
    cbz w12, Ladhesion_done
    mov w1, #12
    ldr d0, [x25, #width_inner]
    ldr d29, [x25, #first_loss]
    fsub d0, d0, d29
    ldr w0, [x28, #TC.save + 160]
    cbnz w0, Ladhesion_outer
    ldr d29, [x24, #half]
    fmul d0, d0, d29
Ladhesion_outer:
    ldr w13, [x25, #brim_count]
    cmp w0, w13
    b.lo Ladhesion_offset
    mov w1, #11
    b.ne Ladhesion_offset
    ldr d29, [x24, #skirt_gap]
    fadd d0, d0, d29
Ladhesion_offset:
    str w1, [x28, #TC.save + 152]
    ldr d29, [x24, #units]
    fmul d0, d0, d29
    ldr q29, [x24, #sign_both]
    eor v0.16b, v0.16b, v29.16b
    cbnz w0, Ladhesion_ready
    ldr d29, [x4, #LAYER.grow]
    fadd d0, d0, d29
Ladhesion_ready:
    str wzr, [x28, #TC.track]
    str wzr, [x28, #TC.lazy]
    ldr x0, [x24, #wall_eps]
    str x0, [x28, #TC.eps]
    ldr x0, [x24, #wall_eps2]
    str x0, [x28, #TC.eps2]
    ldr x0, [x24, #wall_area]
    str x0, [x28, #TC.min_area]
    invoke offset
    invoke clip_adhesion
    ldr w12, [x28, #TC.save + 160]
    add w12, w12, #1
    str w12, [x28, #TC.save + 160]
    ldr w12, [x28, #TC.brims]
    subs w12, w12, #1
    str w12, [x28, #TC.brims]
    b.eq Ladhesion_done
    ldr x4, [x28, #TC.dst]
    add x5, x28, #TC.setN0
    add x0, x28, #TC.setN1
    cmp x5, x4
    csel x5, x0, x5, eq
    b Ladhesion_loop
Ladhesion_done:
    ret

clip_adhesion:
    ldr x0, [x28, #TC.dst]
    ldr x8, [x0]
    ldr x9, [x0, #SET.y]
    ldr d0, [x25, #width_inner]
    ldr d29, [x24, #units]
    fmul d0, d0, d29
    ldr d29, [x24, #half]
    fmul d0, d0, d29
    fcvtns w23, d0
    ldr w10, [x25, #bed_limit]
    ldr w11, [x25, #bed_limit + 4]
    sub w10, w10, w23
    sub w11, w11, w23
    add x16, x24, #cell_inv
    ld1r {v12.2d}, [x16]
    ldr d14, [x25, #raster_x]
    mov w19, #0
Lclip_adhesion_contour:
    ldr x0, [x28, #TC.dst]
    ldr w13, [x0, #SET.nc]
    cmp w19, w13
    b.hs Lclip_adhesion_done
    ldr x5, [x0, #SET.cs]
    ldr w21, [x5, x19, lsl #2]
    ldr x5, [x0, #SET.cn]
    ldr w22, [x5, x19, lsl #2]
    add w22, w22, w21
    add w19, w19, #1
    mov w1, w21
    mov w5, #0
Lclip_adhesion_area:
    ldrsw x0, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ldrsw x2, [x16, #4]
    mul x0, x0, x2
    add x5, x5, x0
    ldrsw x0, [x9, x1, lsl #2]
    add x16, x8, x1, lsl #2
    ldrsw x2, [x16, #4]
    mul x0, x0, x2
    sub x5, x5, x0
    add w1, w1, #1
    cmp w1, w22
    b.lo Lclip_adhesion_area
    cmp x5, #0
    b.le Lclip_adhesion_contour
    ldr w20, [x28, #TC.npoint]
    ldr s0, [x8, x21, lsl #2]
    add x16, x9, x21, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
Lclip_adhesion_edge:
    add w21, w21, #1
    ldr s2, [x8, x21, lsl #2]
    add x16, x9, x21, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fsub v4.2d, v2.2d, v0.2d
    ldr q29, [x24, #abs_mask]
    and v6.16b, v4.16b, v29.16b
    zip2 v8.2d, v6.2d, v6.2d
    fmaxnm d6, d6, d8
    ldr d29, [x24, #clip_inv]
    fmul d6, d6, d29
    fcvtzs w1, d6
    add w1, w1, #1
    scvtf d6, w1
    dup v6.2d, v6.d[0]
    fdiv v4.2d, v4.2d, v6.2d
    add w1, w1, #1
Lclip_adhesion_point:
    fcvtns v29.2d, v0.2d
    xtn v6.2s, v29.2d
    fmov w0, s6
    umov w2, v6.s[1]
    cmp w0, w23
    b.lt Lclip_adhesion_outside
    cmp w2, w23
    b.lt Lclip_adhesion_outside
    cmp w0, w10
    b.gt Lclip_adhesion_outside
    cmp w2, w11
    b.gt Lclip_adhesion_outside
    ldr w12, [x25, #supports]
    cbz w12, Lclip_adhesion_inside
    fmul v8.2d, v0.2d, v12.2d
    fcvtns v8.2d, v8.2d
    xtn v8.2s, v8.2d
    sub v8.4s, v8.4s, v14.4s
    fmov w5, s8
    umov w4, v8.s[1]
    ldr w13, [x25, #raster_rows]
    cmp w4, w13
    b.hs Lclip_adhesion_inside
    ldr w13, [x25, #raster_stride]
    mul w4, w4, w13
    ldr w0, [x25, #raster_stride]
    lsl w0, w0, #3
    cmp w5, w0
    b.hs Lclip_adhesion_inside
    ldr x0, [x25, #support_grid]
    ldr x2, [x25, #low_grid]
    add x0, x0, x4
    add x2, x2, x4
    ldr w13, [x25, #rib_clearance]
    sub w5, w5, w13
    ldr w4, [x25, #raster_stride]
    str x1, [sp, #-16]!
    ldr w1, [x25, #rib_clearance]
    mul w1, w1, w4
    sub x0, x0, x1
    sub x2, x2, x1
    ldr w1, [x25, #rib_clearance]
    lsl w1, w1, #1
    add w1, w1, #1
Lclip_adhesion_test:
    str x5, [sp, #-16]!
    str x1, [sp, #-16]!
    ldr w1, [x25, #rib_clearance]
    lsl w1, w1, #1
    add w1, w1, #1
Lclip_adhesion_sample:
    asr w13, w5, #5
    add x16, x0, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w5
    and w12, w12, w14
    cbnz w12, Lclip_adhesion_blocked
    asr w13, w5, #5
    add x16, x2, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w5
    and w12, w12, w14
    cbnz w12, Lclip_adhesion_blocked
    add w5, w5, #1
    subs w1, w1, #1
    b.ne Lclip_adhesion_sample
    ldr x1, [sp], #16
    ldr x5, [sp], #16
    add x0, x0, x4
    add x2, x2, x4
    subs w1, w1, #1
    b.ne Lclip_adhesion_test
    ldr x1, [sp], #16
Lclip_adhesion_inside:
    ldr w12, [x28, #TC.save + 152]
    cmp w12, #12
    b.ne Lclip_adhesion_accepted
    add x16, x24, #clip_inv
    ld1r {v8.2d}, [x16]
    fmul v8.2d, v8.2d, v0.2d
    fcvtns v8.2d, v8.2d
    xtn v8.2s, v8.2d
    fmov w0, s8
    umov w5, v8.s[1]
    lsl w5, w5, #12
    add w5, w5, w0
    ldr w0, [x28, #TC.save + 164]
    movz w13, #0x20, lsl #16
    cmp w0, w13
    b.hs too_complex
    add x16, x28, x0, lsl #2
    movz x17, #0x9d00, lsl #0
    movk x17, #0x2043, lsl #16
    add x16, x16, x17
    str w5, [x16]
    ldr w12, [x28, #TC.save + 164]
    add w12, w12, #1
    str w12, [x28, #TC.save + 164]
Lclip_adhesion_accepted:
    ldr w13, [x28, #TC.npoint]
    cmp w20, w13
    b.eq Lclip_adhesion_store
    cmp w1, #1
    b.ne Lclip_adhesion_advance
Lclip_adhesion_store:
    invoke Lclip_adhesion_append
    b Lclip_adhesion_advance
Lclip_adhesion_blocked:
    ldr x1, [sp], #16
    ldr x5, [sp], #16
    ldr x1, [sp], #16
Lclip_adhesion_outside:
    ldr w13, [x28, #TC.npoint]
    cmp w20, w13
    b.eq Lclip_adhesion_advance
    fsub v6.2d, v0.2d, v4.2d
    fcvtns v6.2d, v6.2d
    xtn v6.2s, v6.2d
    invoke Lclip_adhesion_append
    invoke Lclip_adhesion_flush
Lclip_adhesion_advance:
    fadd v0.2d, v0.2d, v4.2d
    subs w1, w1, #1
    b.ne Lclip_adhesion_point
    mov v0.16b, v2.16b
    cmp w21, w22
    b.lo Lclip_adhesion_edge
    invoke Lclip_adhesion_flush
    b Lclip_adhesion_contour
Lclip_adhesion_append:
    movz w13, #0xffe0, lsl #0
    movk w13, #0x1f, lsl #16
    cmp w20, w13
    b.hi too_complex
    add x16, x28, x20, lsl #2
    movz x17, #0x87c0, lsl #0
    movk x17, #0x1c8e, lsl #16
    add x16, x16, x17
    str s6, [x16]
    umov w12, v6.s[1]
    add x16, x28, x20, lsl #2
    movz x17, #0x9900, lsl #0
    movk x17, #0x1d0e, lsl #16
    add x16, x16, x17
    str w12, [x16]
    add w20, w20, #1
    ret
Lclip_adhesion_flush:
    ldr w4, [x28, #TC.npoint]
    mov w2, w20
    sub w2, w2, w4
    cmp w2, #2
    b.hi Lclip_adhesion_keep
    b.lo Lclip_adhesion_reset
    add x16, x28, x4, lsl #2
    movz x17, #0x87c0, lsl #0
    movk x17, #0x1c8e, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x87c4, lsl #0
    movk x17, #0x1c8e, lsl #16
    add x16, x16, x17
    ldr w13, [x16]
    sub w0, w0, w13
    sxtw x0, w0
    mul x0, x0, x0
    add x16, x28, x4, lsl #2
    movz x17, #0x9900, lsl #0
    movk x17, #0x1d0e, lsl #16
    add x16, x16, x17
    ldr w5, [x16]
    add x16, x28, x4, lsl #2
    movz x17, #0x9904, lsl #0
    movk x17, #0x1d0e, lsl #16
    add x16, x16, x17
    ldr w13, [x16]
    sub w5, w5, w13
    sxtw x5, w5
    mul x5, x5, x5
    add x0, x0, x5
    movz x13, #0x1000, lsl #0
    movk x13, #0x5f5e, lsl #16
    cmp x0, x13
    b.lo Lclip_adhesion_reset
Lclip_adhesion_keep:
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    ldr w1, [x28, #TC.save + 164]
    cbz w1, Lclip_adhesion_attach
    ldr w12, [x28, #TC.save + 160]
    cbz w12, Lclip_adhesion_mark
Lclip_adhesion_probe:
    sub w1, w1, #1
    add x16, x28, x1, lsl #2
    movz x17, #0x9d00, lsl #0
    movk x17, #0x2043, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    area x16, UMC+8192
    asr w13, w0, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w0
    and w12, w12, w14
    cbnz w12, Lclip_adhesion_mark
    cbnz w1, Lclip_adhesion_probe
    ldr x2, [sp], #16
    ldr x1, [sp], #16
    b Lclip_adhesion_reset
Lclip_adhesion_mark:
    ldr w1, [x28, #TC.save + 164]
    mov w0, w23
    add w0, w0, w0
    mov w13, #5000
    add w0, w0, w13
    mov w2, #0
    mov w5, #10000
    udiv w12, w0, w5
    msub w2, w12, w5, w0
    mov w0, w12
    str w0, [x28, #TC.save + 168]
Lclip_adhesion_sample_mark:
    sub w1, w1, #1
    add x16, x28, x1, lsl #2
    movz x17, #0x9d00, lsl #0
    movk x17, #0x2043, lsl #16
    add x16, x16, x17
    ldr w5, [x16]
    ldr w2, [x28, #TC.save + 168]
    lsl w0, w2, #12
    sub w5, w5, w0
    sub w5, w5, w2
    lsl w2, w2, #1
    add w2, w2, #1
    str x1, [sp, #-16]!
    mov w1, w2
Lclip_adhesion_mark_row:
    mov w0, w2
Lclip_adhesion_mark_bit:
    area x16, UMC+8192
    asr w13, w5, #5
    add x16, x16, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w5
    orr w12, w12, w14
    str w12, [x16]
    add w5, w5, #1
    subs w0, w0, #1
    b.ne Lclip_adhesion_mark_bit
    sub w5, w5, w2
    mov w13, #4096
    add w5, w5, w13
    subs w1, w1, #1
    b.ne Lclip_adhesion_mark_row
    ldr x1, [sp], #16
    cbnz w1, Lclip_adhesion_sample_mark
Lclip_adhesion_attach:
    ldr x2, [sp], #16
    mov v10.16b, v0.16b
    ldr w1, [x28, #TC.save + 152]
    ldr d29, [x25, #width_inner]
    fcvt s0, d29
    invoke add_path
    mov v0.16b, v10.16b
    ldr x1, [sp], #16
Lclip_adhesion_reset:
    str wzr, [x28, #TC.save + 164]
    ldr w20, [x28, #TC.npoint]
Lclip_adhesion_done:
    ret
