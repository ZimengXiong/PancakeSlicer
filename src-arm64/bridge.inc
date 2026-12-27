bridge_axis:
    ldr w0, [x28, #TC.layer]
    mov w2, w0
    mov w13, #1
    and w2, w2, w13
    str w2, [x28, #TC.direction]
    mov w13, #1
    str w13, [x28, #TC.grounded]
    cbz w0, Lbridge_axis_done
    ldr w23, [x25, #raster_stride]
    ldr x1, [x25, #raster_size]
    mul x0, x0, x1
    ldr x13, [x25, #need_grid]
    add x0, x0, x13
    str x0, [x28, #TC.map]
    mov w22, #0
    mov w2, #0
Lbridge_axis_score:
    ldr x4, [x0]
    cbz x4, Lbridge_axis_next
    add w2, w2, #1
    ldr x13, [x0, x23]
    and x4, x4, x13
    add x16, x0, x23, lsl #1
    ldr x13, [x16]
    and x4, x4, x13
    lsr x5, x4, #1
    and x5, x5, x4
    mov x4, x5
    lsr x5, x5, #2
    and x5, x5, x4
    fmov d31, x5
    cnt v31.8b, v31.8b
    addv b31, v31.8b
    umov w5, v31.b[0]
    add w22, w22, w5
    cmp w22, #12
    b.hs Lbridge_axis_large
Lbridge_axis_next:
    add x0, x0, #8
    subs x1, x1, #8
    b.ne Lbridge_axis_score
    cbz w2, Lbridge_axis_done
Lbridge_axis_large:
    str wzr, [x28, #TC.grounded]
Lbridge_axis_done:
    ret

prepare_core:
    ldr x8, [x4]
    ldr x9, [x4, #SET.y]
    ldr x10, [x4, #SET.cs]
    ldr x11, [x4, #SET.cn]
    mov w19, #0
    ldr w0, [x28, #TC.direction]
    str w19, [x28, #TC.axes]
    str w19, [x28, #TC.scoring]
    cmp w22, #12
    b.lo Lprepare_core_contour
    ldr w12, [x28, #TC.grounded]
    cbnz w12, Lprepare_core_contour
    mov w13, #1
    str w13, [x28, #TC.scoring]
Lprepare_core_contour:
    ldr w1, [x10, x19, lsl #2]
    ldr w2, [x11, x19, lsl #2]
    add w2, w2, w1
    mov w5, #0
Lprepare_core_edge:
    add x16, x28, x1, lsl #2
    movz x17, #0x46c0, lsl #0
    movk x17, #0x5db, lsl #16
    add x16, x16, x17
    str w19, [x16]
    ldrsw x0, [x8, x1, lsl #2]
    add x16, x9, x1, lsl #2
    ldrsw x20, [x16, #4]
    mul x0, x0, x20
    add x5, x5, x0
    ldrsw x0, [x9, x1, lsl #2]
    add x16, x8, x1, lsl #2
    ldrsw x20, [x16, #4]
    mul x0, x0, x20
    sub x5, x5, x0
    add w1, w1, #1
    cmp w1, w2
    b.lo Lprepare_core_edge
    movz x0, #0xb800, lsl #0
    movk x0, #0xd964, lsl #16
    movk x0, #0x45, lsl #32
    cmp x5, x0
    cset w12, lo
    add x16, x28, x19
    movz x17, #0x6940, lsl #0
    movk x17, #0x6db, lsl #16
    add x16, x16, x17
    strb w12, [x16]
    ldr w0, [x28, #TC.direction]
    add x16, x28, x19, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    str w0, [x16]
    add x16, x28, x19, lsl #3
    movz x17, #0xbf80, lsl #0
    movk x17, #0x9fb, lsl #16
    add x16, x16, x17
    str xzr, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0x3580, lsl #0
    movk x17, #0x55b, lsl #16
    add x16, x16, x17
    str w19, [x16]
    cmp x5, #0
    b.pl Lprepare_core_next
    mov w13, #-1
    add x16, x28, x19, lsl #2
    movz x17, #0x3580, lsl #0
    movk x17, #0x55b, lsl #16
    add x16, x16, x17
    str w13, [x16]
Lprepare_core_next:
    add w19, w19, #1
    ldr w13, [x4, #SET.nc]
    cmp w19, w13
    b.lo Lprepare_core_contour
    ret

score_bridges:
    ldr x4, [x28, #TC.core]
    ldr w1, [x4, #SET.nc]
    area x5, UX
    mov w0, #0
1:
    str x0, [x5], #8
    subs x1, x1, #1
    b.ne 1b
    mov w19, #0
Lscore_bridges_stroke:
    ldr w13, [x28, #TC.nsolid]
    cmp w19, w13
    b.hs Lscore_bridges_choose
    add x16, x28, x19, lsl #2
    movz x17, #0x1f00, lsl #0
    movk x17, #0x190e, lsl #16
    add x16, x16, x17
    ldr w12, [x16]
    cmp w12, #7
    b.ne Lscore_bridges_next
    add x16, x28, x19, lsl #2
    movz x17, #0xfc80, lsl #0
    movk x17, #0x180d, lsl #16
    add x16, x16, x17
    ldr w2, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0xda00, lsl #0
    movk x17, #0x170d, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0xc8c0, lsl #0
    movk x17, #0x168d, lsl #16
    add x16, x16, x17
    ldr w13, [x16]
    sub w0, w0, w13
    ldr w12, [x28, #TC.dir]
    cmp w12, #2
    b.hs Lscore_bridges_axial
    scvtf d0, w0
    ldr d29, [x24, #root2]
    fdiv d0, d0, d29
    fcvtns w0, d0
Lscore_bridges_axial:
    add x16, x28, x19, lsl #2
    movz x17, #0xdc0, lsl #0
    movk x17, #0x188e, lsl #16
    add x16, x16, x17
    ldr w12, [x16]
    cmp w12, #3
    b.eq Lscore_bridges_held
    negs w0, w0
    sxtw x0, w0
Lscore_bridges_held:
    add x16, x28, x2, lsl #3
    movz x17, #0x9d00, lsl #0
    movk x17, #0x7fb, lsl #16
    add x16, x16, x17
    ldr x12, [x16]
    add x12, x12, x0
    add x16, x28, x2, lsl #3
    movz x17, #0x9d00, lsl #0
    movk x17, #0x7fb, lsl #16
    add x16, x16, x17
    str x12, [x16]
Lscore_bridges_next:
    add w19, w19, #1
    b Lscore_bridges_stroke
Lscore_bridges_choose:
    ldr w2, [x28, #TC.dir]
    ldr w1, [x4, #SET.nc]
Lscore_bridges_loop:
    sub w1, w1, #1
    add x16, x28, x1, lsl #3
    movz x17, #0x9d00, lsl #0
    movk x17, #0x7fb, lsl #16
    add x16, x16, x17
    ldr x0, [x16]
    add x16, x28, x1, lsl #3
    movz x17, #0xbf80, lsl #0
    movk x17, #0x9fb, lsl #16
    add x16, x16, x17
    ldr x13, [x16]
    cmp x0, x13
    b.le Lscore_bridges_skip
    add x16, x28, x1, lsl #3
    movz x17, #0xbf80, lsl #0
    movk x17, #0x9fb, lsl #16
    add x16, x16, x17
    str x0, [x16]
    add x16, x28, x1, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    str w2, [x16]
Lscore_bridges_skip:
    cbnz w1, Lscore_bridges_loop
    ret

mark_overhangs:
    ldr w12, [x28, #TC.grounded]
    cbnz w12, Lmark_overhangs_done
    area x8, PV_X
    area x9, PV_Y
    add x16, x24, #cell_inv
    ld1r {v12.2d}, [x16]
    ldr d14, [x25, #raster_x]
    ldr x5, [x28, #TC.map]
    ldr w23, [x25, #raster_stride]
    lsl w21, w23, #3
    mov x0, x5
    ldr x13, [x25, #need_grid]
    sub x0, x0, x13
    ldr x13, [x25, #model_grid]
    add x0, x0, x13
    ldr x13, [x25, #raster_size]
    sub x0, x0, x13
    str x0, [x28, #TC.save + 160]
    mov w19, #0
Lmark_overhangs_path:
    ldr w13, [x28, #TC.npath]
    cmp w19, w13
    b.hs Lmark_overhangs_done
    add x16, x28, x19, lsl #2
    movz x17, #0xf080, lsl #0
    movk x17, #0x1e52, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    add w19, w19, #1
    cmp w0, #1
    b.hi Lmark_overhangs_path
Lmark_overhangs_wall:
    add x16, x28, x19, lsl #2
    movz x17, #0x1bc, lsl #0
    movk x17, #0x1e63, lsl #16
    add x16, x16, x17
    ldr w12, [x16]
    cbz w12, Lmark_overhangs_path
    add x16, x28, x19, lsl #2
    movz x17, #0xddfc, lsl #0
    movk x17, #0x1e32, lsl #16
    add x16, x16, x17
    ldr w4, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0xef3c, lsl #0
    movk x17, #0x1e42, lsl #16
    add x16, x16, x17
    ldr w20, [x16]
    add w20, w20, w4
    ldr x5, [x28, #TC.save + 160]
    str wzr, [x28, #TC.save + 168]
    mov w10, #0
    mov w11, #0
    ldr s0, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v0.s}[1], [x16]
    sxtl v0.2d, v0.2s
    scvtf v0.2d, v0.2d
    fmul v0.2d, v0.2d, v12.2d
Lmark_overhangs_sample_edge:
    add w4, w4, #1
    ldr s2, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    fmul v2.2d, v2.2d, v12.2d
    fsub v4.2d, v2.2d, v0.2d
    fmul v6.2d, v4.2d, v4.2d
    faddp v6.2d, v6.2d, v6.2d
    fsqrt d6, d6
    fcvtzs w1, d6
    add w1, w1, #1
    add w0, w1, w10
    movz w13, #0xffe0, lsl #0
    movk w13, #0x1f, lsl #16
    cmp w0, w13
    b.hi too_complex
    scvtf d6, w1
    dup v6.2d, v6.d[0]
    fdiv v4.2d, v4.2d, v6.2d
    ldr q29, [x24, #half]
    fmul v8.2d, v4.2d, v29.2d
Lmark_overhangs_sample:
    fadd v6.2d, v0.2d, v8.2d
    fcvtzs v6.2d, v6.2d
    xtn v6.2s, v6.2d
    sub v6.4s, v6.4s, v14.4s
    fmov w0, s6
    umov w2, v6.s[1]
    mul w2, w2, w21
    add w2, w2, w0
    mov w0, #0
    asr w13, w2, #5
    add x16, x5, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w2
    and w12, w12, w14
    cbnz w12, Lmark_overhangs_backed
    add w22, w2, #1
    asr w13, w22, #5
    add x16, x5, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w22
    and w12, w12, w14
    cbnz w12, Lmark_overhangs_backed
    add w22, w22, w21
    asr w13, w22, #5
    add x16, x5, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w22
    and w12, w12, w14
    cbnz w12, Lmark_overhangs_backed
    sub w22, w22, #1
    asr w13, w22, #5
    add x16, x5, w13, sxtw #2
    ldr w12, [x16]
    mov w14, #1
    lsl w14, w14, w22
    and w12, w12, w14
    cbnz w12, Lmark_overhangs_backed
Lmark_overhangs_air:
    mov w0, w2
Lmark_overhangs_backed:
    orr w11, w11, w0
    cmp w0, #1
    ldr w12, [x28, #TC.save + 168]
    cinc w12, w12, lo
    str w12, [x28, #TC.save + 168]
    add x16, x28, x10, lsl #2
    movz x17, #0x46c0, lsl #0
    movk x17, #0x5db, lsl #16
    add x16, x16, x17
    str w0, [x16]
    add x16, x28, x10, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    str w4, [x16]
    fadd v0.2d, v0.2d, v4.2d
    add w10, w10, #1
    subs w1, w1, #1
    b.ne Lmark_overhangs_sample
    mov v0.16b, v2.16b
    add w0, w4, #1
    cmp w0, w20
    b.lo Lmark_overhangs_sample_edge
    ldr x5, [x28, #TC.map]
    cbz w11, Lmark_overhangs_path
    ldr w12, [x28, #TC.save + 168]
    cbnz w12, Lmark_overhangs_supported
    ldr w12, [x25, #supports]
    cbnz w12, Lmark_overhangs_supported
    add x16, x28, x19, lsl #2
    movz x17, #0xf07c, lsl #0
    movk x17, #0x1e52, lsl #16
    add x16, x16, x17
    ldr w12, [x16]
    cbnz w12, Lmark_overhangs_supported
    mov w13, #1
    str w13, [x25, #floating]
Lmark_overhangs_supported:
    area x22, FLAG+16
    str x5, [sp, #-16]!
    sub x5, x22, #16
    add w1, w10, #32
    mov w0, #0
    movi v31.16b, #0
1:
    str q31, [x5], #16
    subs x1, x1, #16
    b.hi 1b
    ldr x5, [sp], #16
    mov w1, #0
    add x16, x28, x10, lsl #2
    movz x17, #0x46bc, lsl #0
    movk x17, #0x5db, lsl #16
    add x16, x16, x17
    ldr w2, [x16]
Lmark_overhangs_pair:
    add x16, x28, x1, lsl #2
    movz x17, #0x46c0, lsl #0
    movk x17, #0x5db, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    cbz w0, Lmark_overhangs_next_pair
    cbz w2, Lmark_overhangs_next_pair
    cmp w0, w2
    b.eq Lmark_overhangs_next_pair
    mov x13, #-1
    add x16, x22, x1
    str x13, [x16, #-6]
    mov w13, #-1
    add x16, x22, x1
    str w13, [x16, #2]
Lmark_overhangs_next_pair:
    mov w2, w0
    add w1, w1, #1
    cmp w1, w10
    b.lo Lmark_overhangs_pair
    ldr x0, [x22, #-8]
    add x16, x22, x10
    ldr x12, [x16, #-8]
    orr x12, x12, x0
    add x16, x22, x10
    str x12, [x16, #-8]
    ldr x0, [x22, x10]
    ldr x12, [x22]
    orr x12, x12, x0
    str x12, [x22]
    add x16, x28, x19, lsl #2
    movz x17, #0xddfc, lsl #0
    movk x17, #0x1e32, lsl #16
    add x16, x16, x17
    ldr w4, [x16]
    ldr w20, [x28, #TC.npoint]
    mov w11, w20
    mov w1, #0
    mov w13, #-1
    add x16, x28, x10, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    str w13, [x16]
    ldr w0, [x8, x4, lsl #2]
    str w0, [x8, x20, lsl #2]
    ldr w0, [x9, x4, lsl #2]
    str w0, [x9, x20, lsl #2]
Lmark_overhangs_group:
    add x16, x28, x1, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    ldr w4, [x16]
    mov w2, w1
Lmark_overhangs_count:
    add w2, w2, #1
    add x16, x28, x2, lsl #2
    movz x17, #0x2440, lsl #0
    movk x17, #0x4db, lsl #16
    add x16, x16, x17
    ldr w13, [x16]
    cmp w4, w13
    b.eq Lmark_overhangs_count
    mov w0, w2
    sub w0, w0, w1
    scvtf d0, w0
    dup v0.2d, v0.d[0]
    ldr s2, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v2.s}[1], [x16]
    sxtl v2.2d, v2.2s
    scvtf v2.2d, v2.2d
    sub w4, w4, #1
    ldr s4, [x8, x4, lsl #2]
    add x16, x9, x4, lsl #2
    ld1 {v4.s}[1], [x16]
    sxtl v4.2d, v4.2s
    scvtf v4.2d, v4.2d
    add w4, w4, #1
    fsub v6.2d, v2.2d, v4.2d
    fdiv v6.2d, v6.2d, v0.2d
    mov w0, w1
    str x0, [sp, #-16]!
Lmark_overhangs_part:
    ldrb w0, [x22, x1]
    add w1, w1, #1
    cmp w1, w2
    b.eq Lmark_overhangs_vertex
    ldrb w13, [x22, x1]
    cmp w0, w13
    b.eq Lmark_overhangs_part
    mov w0, w1
    ldr w13, [sp]
    sub w0, w0, w13
    scvtf d0, w0
    dup v0.2d, v0.d[0]
    mov v29.16b, v4.16b
    fmla v29.2d, v0.2d, v6.2d
    mov v0.16b, v29.16b
    b Lmark_overhangs_store
Lmark_overhangs_vertex:
    mov v0.16b, v2.16b
Lmark_overhangs_store:
    add x16, x28, x19, lsl #2
    movz x17, #0xf07c, lsl #0
    movk x17, #0x1e52, lsl #16
    add x16, x16, x17
    ldr w0, [x16]
    add x16, x22, x1
    ldrb w12, [x16, #-1]
    cbz w12, Lmark_overhangs_regular
    mov w0, #8
Lmark_overhangs_regular:
    add x16, x28, x20
    movz x17, #0xaa40, lsl #0
    movk x17, #0x1d8e, lsl #16
    add x16, x16, x17
    strb w0, [x16]
    add w20, w20, #1
    movz w13, #0x1c, lsl #16
    cmp w20, w13
    b.hs too_complex
    fcvtns v0.2d, v0.2d
    xtn v0.2s, v0.2d
    str s0, [x8, x20, lsl #2]
    umov w12, v0.s[1]
    str w12, [x9, x20, lsl #2]
    cmp w1, w2
    b.lo Lmark_overhangs_part
    ldr x0, [sp], #16
    cmp w1, w10
    b.lo Lmark_overhangs_group
    add w20, w20, #1
    str w20, [x28, #TC.npoint]
    sub w20, w20, w11
    add x16, x28, x19, lsl #2
    movz x17, #0xddfc, lsl #0
    movk x17, #0x1e32, lsl #16
    add x16, x16, x17
    str w11, [x16]
    add x16, x28, x19, lsl #2
    movz x17, #0xef3c, lsl #0
    movk x17, #0x1e42, lsl #16
    add x16, x16, x17
    str w20, [x16]
    mov w13, #1
    add x16, x28, x19
    movz x17, #0xbb7f, lsl #0
    movk x17, #0x1dae, lsl #16
    add x16, x16, x17
    strb w13, [x16]
    b Lmark_overhangs_path
Lmark_overhangs_done:
    ret
